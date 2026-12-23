#include <iostream>
#include <string>
#include <string_view>
#include <array>
#include <stdexcept>
#include <winsock2.h>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <utility>

#include "socket.hpp"
#include "thread_pool.hpp"
#include "logger.hpp"
#include "metrics.hpp"
#include "router.hpp"
#include "api/status_api.hpp"

#include <thread>
#include <atomic>
#include <csignal>

namespace fs = std::filesystem;

void handle_client(Socket client_socket, const Router& router, ServerMetrics& metrics)
{
    //register new client request
    ConnectionGuard conn_guard(metrics);

    //Buffer anlegen -> liegt im Stack
    std::array<char, 4096> buffer{};

    //Daten aus Netzwerk-Puffer holen
    int bytes_received = recv(client_socket.get(), buffer.data(), static_cast<int>(buffer.size()) -1, 0);

    //Body bereits per Default anlegen
    std::string body = "<h1>C++ Server Response!</h1>";
    std::string response_code = "HTTP/1.1 200 OK\r\n";

    if (bytes_received > 0) 
    {
        //Pointer auf buffer mit string_view
        std::string_view request(buffer.data(), static_cast<size_t>(bytes_received));

        std::string response;

        //Für GET Pfad nur auf erste Zeile von der Request gehen
        size_t line_end = request.find("\r\n");
        std::string_view first_line = request.substr(0, line_end);

        //Erster Space direkt nach GET finden
        size_t first_space = first_line.find(' ');
        //Zweiter Space nach dem Pfad finden
        size_t second_space = first_line.find(' ', first_space + 1);

        //Prüfen das eine Position gefunden wurde
        if (first_space == std::string_view::npos || second_space == std::string_view::npos)
        {
            //Kaputte Request
            return;
        };

        //Pfad ausschneiden
        std::string_view path = first_line.substr(first_space + 1, second_space - (first_space + 1));

        //Path Traversel verhindern
        if (path.find("..") != std::string_view::npos) 
        {
            body = "<h1>403 - Forbidden</h1>";
            response_code = "HTTP/1.1 403 Forbidden\r\n";
        }
        else
        {
            //api check
            if (auto json_body = router.dispatch_get(path); json_body.has_value())
            {
                
                response = std::format(
                "HTTP/1.1 200 OK\r\n"
                "Content-Type: application/json\r\n"
                "Content-Length: {}\r\n"
                "Connection: close\r\n\r\n{}",
                json_body->size(),
                *json_body
                );
                
                log_info("GET " + std::string(path) + " -> 200 OK (API)");
                send(client_socket.get(), response.data(), static_cast<int>(response.size()), 0);
                return;
            }


            //link to index path
            if (path == "/") 
            {
                path = "/index.html";
            }

            //Erstes slash abschneiden
            fs::path file_path = fs::path("www") / path.substr(1);

            if (fs::exists(file_path) && fs::is_regular_file(file_path))
            {
                std::ifstream file(file_path, std::ios::binary);
                std::ostringstream ss;
                ss << file.rdbuf();

                body = ss.str();
                response_code = "HTTP/1.1 200 OK\r\n";
                log_info(std::string(first_line) + " -> 200 OK");
            }
            else
            {
                body = "<h1>404 - Seite nicht gefunden</h1>";
                response_code = "HTTP/1.1 404 Not Found\r\n";
                log_warn(std::string(first_line) + " -> 404 Not Found");
            };
        };

        

        response = 
        response_code +
        "Content-Type: text/html; charset=utf-8\r\n"
        "Content-Length: " + std::to_string(body.size()) + "\r\n"
        "Connection: close\r\n"
        "\r\n" +
        body;

        //Response Senden
        send(client_socket.get(), response.data(), static_cast<int>(response.size()), 0);

    };
};

//atomic verbietet den wert vom bool einmalig in den cache zu laden
//somit muss die while loop im main bei jedem durchlauf g_running neu auslesen, sonst wäre es quasi while(true)
std::atomic<bool> g_running{true};
Socket* g_listen_socket = nullptr;

void handle_signal(int signal)
{
    if (signal == SIGINT)
    {
        g_running = false;

        if (g_listen_socket)
        {
            g_listen_socket->close();
        }
    }
}


int main()
{
    WSADATA wsa;
    int result = WSAStartup(MAKEWORD(2, 2), &wsa); //Winsock Version 2.2

    ServerMetrics metrics;
    Router router;

    api::register_status_routes(router, metrics);

    //AF_INET = IPv4, SOCK_STREAM = TCP, 0 = Default protocol for TCP -->Netzwerkschnittstelle
    Socket server_socket(socket(AF_INET, SOCK_STREAM, 0));
    if (!server_socket){
        std::cerr << "socket erstellen error\n";
        WSACleanup();
        return 1;
    }

    g_listen_socket = &server_socket;
    //wenn signlas SIGINT ist wird handle_signal aufgerufen
    std::signal(SIGINT, handle_signal);

    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(8080);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    //Socket zu IP und Port zuweisen
    if (bind(server_socket.get(), (sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) 
    {
        std::cerr << "Bind ERROR: " << WSAGetLastError() << '\n';
        WSACleanup();
        return 1;
    };

    //Listen, SOMAXCONN -> Wie viele max. gleichzeiten zugriff haben
    if (listen(server_socket.get(), SOMAXCONN) == SOCKET_ERROR)
    {
        std::cerr << "Listen ERROR: " << WSAGetLastError() << '\n';
        WSACleanup();
        return 1;
    };

    log_info("Server gestartet auf http://localhost:8080 (Ctrl+C zum Beenden)");


    //thread pool -> erster parameter wie viele threads laufen können
    /*
    
    struct lambda {
        const Router& router;
        ServerMetrics& metrics;

        void operator()(Socket s) const {
            handle_client(std::move(s), router, metrics);
        }
    };
    
    */
    ThreadPool pool(std::thread::hardware_concurrency(), [&router, &metrics](Socket client_socket) {
        handle_client(std::move(client_socket), router, metrics);
    });


    while (g_running)
    {
        //mit accept auf eine anfrage warten
        Socket client_socket(accept(server_socket.get(), nullptr, nullptr));
        if (!client_socket) 
        {
            if(!g_running)
            {
                log_info("Shutdown-Signal empfangen. Warte auf laufende Worker-Threads...");
                break;
            }

            std::cerr << "Accept ERROR: " << WSAGetLastError() << '\n';
            continue;
        };

        //client_socket an threadpool übergabe und als aufgabe anhängen
        if(pool.enqueue(std::move(client_socket)) != 1)
        {
            log_warn("To many requests");
            continue;
        };
       
    };
    
    g_listen_socket = nullptr;
    WSACleanup();
}