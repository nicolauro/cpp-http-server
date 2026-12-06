# High-Performance C++20 HTTP Web Server (Windows)

A lightweight, multithreaded HTTP/1.1 web server built from scratch in **Modern C++20** for Windows (Winsock2). This project intentionally avoids external frameworks, focusing instead on strict **RAII**, **zero-copy request parsing**, and an **allocation-free thread pool architecture**.

## Highlights & Architecture

* **RAII Resource Management:** Custom move-only `Socket` and Winsock wrappers ensure deterministic cleanup of OS handles and memory across all execution paths—including errors and shutdowns.
* **Custom C++20 Thread Pool:** Fixed pool of worker threads (`std::thread::hardware_concurrency()`) coordinated via `std::mutex` and `std::condition_variable`. The task queue stores `std::queue<Socket>` directly to eliminate `std::function` heap allocations.
* **Graceful Shutdown:** Clean handling of `SIGINT` (`Ctrl+C`) using `<csignal>` and `std::atomic<bool>`. Active HTTP responses finish sending before worker threads join (`join()`).
* **Thread-Safe Structured Logging:** Lock-minimized console logger (`logger.hpp`) with severity levels (`INFO`, `WARN`, `ERROR`), worker thread IDs, and thread-safe timestamps (`localtime_s` / `localtime_r`) formatted outside the mutex critical section.
* **Static File Serving:** Serves local files from the `www/` directory with proper HTTP status codes (`200 OK`, `404 Not Found`).
* **Basics class**. Just a personal refresh for the C++ basics. 

## Project Structure

```text
├── src/
│   ├── main.cpp           # Server loop, signal handling (Ctrl+C) & request handling
│   ├── socket.hpp         # Move-only RAII wrapper for Windows Sockets
│   ├── thread_pool.hpp    # Multithreaded worker pool using std::queue<Socket>
│   ├── logger.hpp         # Thread-safe structured console logger
│   └── basics.hpp         # Personal C++ refresh
├── www/
│   │── about.html         # Static web assets (pls respect my dead relationship to html/css lol)
│   └── index.html         # Static web assets
└── README.md
```

## Prerequisites

* **OS:** Windows 10 / 11
* **Compiler:** MinGW-w64 (`g++` with C++20 support) or MSVC
* **System Library:** Winsock2 (`ws2_32`)

## Build & Run

Compile with **g++ (MinGW-w64)** from the project root:

```bash
g++ -std=c++20 -O2 -Wall -Wextra src/main.cpp -o server.exe -lws2_32
```

Start the server:

```bash
./server.exe
```

Open your browser and navigate to:

```text
http://localhost:8080
```

Press **`Ctrl + C`** in the terminal to trigger a graceful shutdown—the server will finish processing active connections before exiting cleanly.
