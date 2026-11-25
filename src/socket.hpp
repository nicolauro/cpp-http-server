#pragma once
#include <winsock2.h>
#include <utility>

class Socket 
{
    private:
        SOCKET handle_ = INVALID_SOCKET;

    public:
        Socket() = default;

        explicit Socket(SOCKET handle) : handle_(handle){}

        ~Socket() 
        {
            if (handle_ != INVALID_SOCKET) 
            {
                closesocket(handle_);
            }
        }
};