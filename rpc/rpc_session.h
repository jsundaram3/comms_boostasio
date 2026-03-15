#pragma once
#include <boost/asio.hpp>
#include <memory>
#include <deque>
#include <mutex>
#include "rpc_message.h"
#include "rpc_dispatcher.h"

using boost::asio::ip::tcp;

class RpcSession : public std::enable_shared_from_this<RpcSession>
{
public:
    RpcSession(tcp::socket socket, RpcDispatcher& dispatcher)
        : socket_(std::move(socket)), dispatcher_(dispatcher)
    {}

    void start()
    {
        read_header();
    }

    void send(const RpcMessage& msg)
    {
        auto data = msg.serialize();
        std::lock_guard<std::mutex> lock(write_mutex_);
        write_queue_.push_back(std::move(data));
        if (!writing_)
        {
            writing_ = true;
            do_write();
        }
    }

private:
    tcp::socket socket_;
    RpcDispatcher& dispatcher_;

    RpcHeader header_;
    std::vector<uint8_t> body_;

    std::deque<std::vector<uint8_t>> write_queue_;
    std::mutex write_mutex_;
    bool writing_ = false;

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
                dispatcher_.dispatch(self, msg);
                read_header();
            }
        });
    }

    void do_write()
    {
        auto self = shared_from_this();
        boost::asio::async_write(
            socket_,
            boost::asio::buffer(write_queue_.front()),
            [this, self](boost::system::error_code ec, std::size_t)
            {
                std::lock_guard<std::mutex> lock(write_mutex_);
                if (ec)
                {
                    write_queue_.clear();
                    writing_ = false;
                    return;
                }
                write_queue_.pop_front();
                if (!write_queue_.empty())
                    do_write();
                else
                    writing_ = false;
            }
        );
    }
};