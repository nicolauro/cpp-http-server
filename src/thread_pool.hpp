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
    private:
    //auf std::queue<Socket> umbauen
        std::queue<Socket> tasks_;
        std::vector<std::thread> workers_;

        //wird gebraucht das nicht mehrere threads aufsmal tasks_ bedienen
        std::mutex queue_mutex_;
        std::condition_variable condition_;
        bool stop_ = false;

    public:
        //size_t vorzeichenlose ganzzahl
        explicit ThreadPool (size_t num_threads, std::function<void(Socket)> handler)
        {
            for (size_t i = 0; i < num_threads; ++i)
            {
                //lambda --> anonyme funktion -> [ Capture ] ( Parameter ) { Code }
                workers_.emplace_back([this, handler]{
                    while (true) {
                        Socket client_socket; //invalid_socket hier

                        //dieser bereich dient das lock am ende automatisch aufgelöst wird durch den destructor
                        {
                            //queue_mutex_ locken 
                            std::unique_lock<std::mutex> lock(queue_mutex_);

                            //wait for new task and register thread-id (this)
                            condition_.wait(lock, [this] {
                                return stop_ || !tasks_.empty();
                            });

                            if (stop_ && tasks_.empty())
                            {
                                return;
                            }

                            //erste task aus warteschlange nehmen
                            client_socket = std::move(tasks_.front());
                            //pop löscht die task aus der warteschlange
                            tasks_.pop();

                        }// lock wird freigegeben

                        handler(std::move(client_socket)); //http request abarbeiten
                    }
                });
            }
        }



        //neue aufgabe in warteschlange --> falls überschritten gibt -1 zurück, nodiscard zwingt den return wert zu verwenden
        [[nodiscard]] int enqueue(Socket client_socket) 
        {
            {
                //alls erst locken damit kein datarace entsteht
                //queue_mutex_ locken 
                std::lock_guard<std::mutex> lock(queue_mutex_);

                 //server am herunterfahren oder maximale anfragenanzahl
                if (stop_ || tasks_.size() >= 1000)
                {
                    return -1;
                }

                //neue aufgabe anfügen
                tasks_.push(std::move(client_socket));
            }

            //einen thread wecken
            condition_.notify_one();
            return 1;
        }



        //destructor, alle threads schliessen
        ~ThreadPool(){
            {
                //queue_mutex_ locken 
                std::lock_guard<std::mutex> lock(queue_mutex_);
                stop_ = true;
            }
            condition_.notify_all(); //alle schlafenden worker aufwecken damit while(true) durchlaufen wird

            for(std::thread& worker : workers_)
            {
                //joinable prüft ob der thread noch läuft und das nicht schon ein join() auf den thread wartet. darf nur eines aufsmal
                if (worker.joinable())
                {
                    worker.join(); //warten bis alle worker fertig sind, also in der while(true) ein return kam
                }
            }
        }


    //Maximale anfragenanzahl einbauen
    //if (tasks_.size() >= 1000) -> 503 Service Unavailable

};