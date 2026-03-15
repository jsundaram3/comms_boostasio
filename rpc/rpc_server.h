#pragma once

#include <boost/asio.hpp>
#include "rpc_session.h"
#include "rpc_connection_manager.h"

class RpcServer
{
    using tcp = boost::asio::ip::tcp;

    RpcConnectionManager connections_;

    tcp::acceptor acceptor_;
    RpcDispatcher dispatcher_;

public:

    RpcServer(boost::asio::io_context& io,
              uint16_t port)
        : acceptor_(io,tcp::endpoint(tcp::v4(),port))
    {
        accept();
    }

    RpcDispatcher& dispatcher()
    {
        return dispatcher_;
    }

private:

    void accept()
{
    acceptor_.async_accept(
    [this](auto ec, tcp::socket socket)
    {
        if(!ec)
        {
            auto session =
                std::make_shared<RpcSession>(
                    std::move(socket),
                    dispatcher_);

            connections_.start(session);
        }

        accept();
    });
}
};