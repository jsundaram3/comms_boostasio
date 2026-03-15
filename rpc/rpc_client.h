#pragma once
#include <boost/asio.hpp>
#include <unordered_map>
#include <functional>
#include <deque>
#include <mutex>
#include <memory>
#include <vector>
#include <iostream>
#include "rpc_message.h"

using boost::asio::ip::tcp;

class RpcClient : public std::enable_shared_from_this<RpcClient>
{
public:
    using ResponseHandler = std::function<void(const RpcMessage&)>;

    RpcClient(boost::asio::io_context& io)
        : io_(io), socket_(io), writing_(false)
    {}

    // Connect to server synchronously
    void connect(const std::string& host, int port)
    {
        tcp::resolver resolver(io_);
        auto endpoints = resolver.resolve(host, std::to_string(port));
        boost::asio::connect(socket_, endpoints);

        read_header(); // start async read loop
    }

    // Thread-safe async send
    void send(RpcMessage msg, ResponseHandler handler = nullptr)
    {
        if (handler)
            pending_[msg.header.request_id] = handler;

        auto data = std::make_shared<std::vector<uint8_t>>(msg.serialize());

        bool start_write = false;

        {
            std::lock_guard<std::mutex> lock(write_mutex_);
            write_queue_.push_back(data);
            if (!writing_)
            {
                writing_ = true;
                start_write = true;
            }
        }

        if (start_write)
            do_write(); // call outside lock
    }

private:
    boost::asio::io_context& io_;
    tcp::socket socket_;

    RpcHeader header_;
    std::vector<uint8_t> body_;

    std::unordered_map<uint32_t, ResponseHandler> pending_;

    std::deque<std::shared_ptr<std::vector<uint8_t>>> write_queue_;
    std::mutex write_mutex_;
    bool writing_;

    // ---------------- Async Read Loop ----------------
    void read_header()
    {
        auto self = shared_from_this();
        boost::asio::async_read(
            socket_,
            boost::asio::buffer(&header_, sizeof(header_)),
            [this, self](boost::system::error_code ec, std::size_t)
            {
                if (!ec)
                {
                    body_.resize(header_.size);
                    read_body();
                }
                else
                {
                    std::cerr << "Read header error: " << ec.message() << std::endl;
                }
            });
    }

    void read_body()
    {
        auto self = shared_from_this();
        boost::asio::async_read(
            socket_,
            boost::asio::buffer(body_),
            [this, self](boost::system::error_code ec, std::size_t)
            {
                if (!ec)
                {
                    RpcMessage msg;
                    msg.header = header_;
                    msg.payload = body_;

                    auto it = pending_.find(msg.header.request_id);
                    if (it != pending_.end())
                    {
                        it->second(msg);
                        pending_.erase(it);
                    }

                    read_header(); // continue async read loop
                }
                else
                {
                    std::cerr << "Read body error: " << ec.message() << std::endl;
                }
            });
    }

    // ---------------- Async Write Queue ----------------
    void do_write()
    {
        auto self = shared_from_this();
        std::shared_ptr<std::vector<uint8_t>> message;

        {
            std::lock_guard<std::mutex> lock(write_mutex_);
            if (write_queue_.empty())
            {
                writing_ = false;
                return;
            }

            message = write_queue_.front(); // get shared_ptr
        }

        boost::asio::async_write(
            socket_,
            boost::asio::buffer(*message),
            [this, self, message](boost::system::error_code ec, std::size_t /*length*/)
            {
                bool continue_write = false;

                {
                    std::lock_guard<std::mutex> lock(write_mutex_);
                    if (ec)
                    {
                        write_queue_.clear();
                        writing_ = false;
                        std::cerr << "Write error: " << ec.message() << std::endl;
                        return;
                    }

                    write_queue_.pop_front();
                    if (!write_queue_.empty())
                        continue_write = true;
                    else
                        writing_ = false;
                }

                if (continue_write)
                    do_write(); // call outside lock to prevent deadlock
            });
    }
};