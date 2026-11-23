#include <iostream>
#include <string>
#include <string_view>
#include <array>
#include <stdexcept>
#include <winsock2.h>

int main()
{
    WSADATA wsa;
    int result = WSAStartup(MAKEWORD(2, 2), &wsa); //Winsock Version 2.2

    //AF_INET = IPv4, SOCK_STREAM = TCP, 0 = Default protocol for TCP -->Netzwerkschnittstelle
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    
    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(8080);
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

    //mit accept auf eine anfrage warten
    SOCKET client_fd = accept(server_fd, nullptr, nullptr);
    if ( client_fd == SOCKET_ERROR) 
    {
        std::cerr << "Accept ERROR: " << WSAGetLastError() << '\n';
        closesocket(server_fd);
        WSACleanup();
        return 1;
    };

    //Buffer anlegen
    std::array<char, 4096> buffer{};

    //Daten aus Netzwerk-Puffer holen
    int bytes_received = recv(client_fd, buffer.data(), static_cast<int>(buffer.size()) -1, 0);

    if (bytes_received > 0) 
    {
        std::cout << buffer.data();
    };

    std::string body = "<h1>C++ Server Response!</h1>";
    std::string response = 
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: text/html; charset=utf-8\r\n"
        "Content-Length: " + std::to_string(body.size()) + "\r\n"
        "Connection: close\r\n"
        "\r\n" +
        body;

    //Response Senden
    send(client_fd, response.data(), static_cast<int>(response.size()), 0);

    closesocket(client_fd);
    closesocket(server_fd);
    WSACleanup();
}