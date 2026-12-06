#pragma once
#include <winsock2.h>
#include <utility>
#include "logger.hpp"

class Socket 
{
    private:
    //member var
        SOCKET handle_ = INVALID_SOCKET;

    public:
    //default constructor
        Socket() = default;

        //explicit zwingt zum instanzieren
        explicit Socket(SOCKET handle) : handle_(handle){}

        //destructor
        ~Socket() 
        {
            if (handle_ != INVALID_SOCKET) 
            {
                closesocket(handle_);
            }
        }

        //close
        void close(){
            if (handle_ != INVALID_SOCKET)
            {
                closesocket(handle_);
                handle_ = INVALID_SOCKET;
            }
        }

        //kopieren verboten
        Socket (const Socket&) = delete;
        Socket& operator=(const Socket&) = delete;

        //move constructor
        Socket(Socket&& other) noexcept
            : handle_(std::exchange(other.handle_, INVALID_SOCKET)){}

        //move zuweisung, schliesst zuerst den alten eigenen socket und übernimmt dann den neuen
        //other ist pointer auf das übergebene objekt
        Socket& operator=(Socket&& other) noexcept
        {
            if ( this != &other)
            {
                close();
                handle_ = std::exchange(other.handle_, INVALID_SOCKET);
            }
            return *this;
        }

        //c++17, zwingt den return wert zu verwenden
        [[nodiscard]] SOCKET get() const noexcept
        {
            return handle_;
        }

        //const macht das der wert nicht verändert werden kann und noexcept garantiert keinen laufzeitfehler
        explicit operator bool() const noexcept 
        {
            return handle_ != INVALID_SOCKET;
        }

};