#include <iostream>
#include <string>
#include <string_view>
#include <array>
#include <stdexcept>
#include <winsock2.h>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace fs = std::filesystem;

int main()
{
    WSADATA wsa;
    int result = WSAStartup(MAKEWORD(2, 2), &wsa); //Winsock Version 2.2

    //AF_INET = IPv4, SOCK_STREAM = TCP, 0 = Default protocol for TCP -->Netzwerkschnittstelle
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    
    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(80);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    //Socket zu IP und Port zuweisen
    if (bind(server_fd, (sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) 
    {
        std::cerr << "Bind ERROR: " << WSAGetLastError() << '\n';
        closesocket(server_fd);
        WSACleanup();
        return 1;
    };

    //Listen, SOMAXCONN -> Wie viele max. gleichzeiten zugriff haben
    if (listen(server_fd, SOMAXCONN) == SOCKET_ERROR)
    {
        std::cerr << "Listen ERROR: " << WSAGetLastError() << '\n';
        closesocket(server_fd);
        WSACleanup();
        return 1;
    };

    while (true)
    {
        //mit accept auf eine anfrage warten
        SOCKET client_fd = accept(server_fd, nullptr, nullptr);
        if ( client_fd == SOCKET_ERROR) 
        {
            std::cerr << "Accept ERROR: " << WSAGetLastError() << '\n';
            closesocket(client_fd);
            continue;
        };

        //Buffer anlegen -> liegt im Stack
        std::array<char, 4096> buffer{};

        //Daten aus Netzwerk-Puffer holen
        int bytes_received = recv(client_fd, buffer.data(), static_cast<int>(buffer.size()) -1, 0);

        //Body bereits per Default anlegen
        std::string body = "<h1>C++ Server Response!</h1>";
        std::string response_code = "HTTP/1.1 200 OK\r\n";

        if (bytes_received > 0) 
        {
            //Pointer auf buffer mit string_view
            std::string_view request(buffer.data(), static_cast<size_t>(bytes_received));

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
                closesocket(client_fd);
                continue;
            };

            //Pfad ausschneiden
            std::string_view path = first_line.substr(first_space + 1, second_space - (first_space + 1));

            //Path Traversel verhindern
            if (path.find("..") != std::string_view::npos) 
            {
                body = "<h1>403 - Forbidden</h1>";
                response_code = "HTTP/1.1 403 Forbidden\r\n";
            };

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
            }
            else
            {
                body = "<h1>404 - Seite nicht gefunden</h1>";
                response_code = "HTTP/1.1 404 Not Found\r\n";
            };

            std::string response = 
            response_code +
            "Content-Type: text/html; charset=utf-8\r\n"
            "Content-Length: " + std::to_string(body.size()) + "\r\n"
            "Connection: close\r\n"
            "\r\n" +
            body;

            //Response Senden
            send(client_fd, response.data(), static_cast<int>(response.size()), 0);

        };

        
       

        closesocket(client_fd);
    };
    
    //Wird zurzeit nie erreicht
    closesocket(server_fd);
    WSACleanup();
}