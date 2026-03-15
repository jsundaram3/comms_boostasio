#pragma once
#include <boost/asio.hpp>
#include <vector>
#include <thread>

class ThreadPool
{
    boost::asio::io_context io_;
    std::vector<std::thread> workers_;

public:

    ThreadPool(size_t n)
    {
        for(size_t i=0;i<n;i++)
        {
            workers_.emplace_back([this]{
                io_.run();
            });
        }
    }

    boost::asio::io_context& get_io()
    {
        return io_;
    }

    void join()
    {
        for(auto& w:workers_)
            w.join();
    }
};