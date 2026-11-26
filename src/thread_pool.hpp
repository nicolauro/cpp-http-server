#pragma once

#include <vector>
#include <queue>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <functional>

#include "socket.hpp"

class ThreadPool
{
    std::queue<Socket> sockets;


};