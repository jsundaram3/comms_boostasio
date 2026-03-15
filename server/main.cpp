#include <boost/asio.hpp>
#include "../rpc/rpc_server.h"
#include "banking_service_impl.h"
#include "banking_generated.h"

int main()
{
    boost::asio::io_context io;

    RpcServer server(io,9000);

    BankingServiceImpl service;

    server.dispatcher().register_handler(
        banking::RpcMethod_GetBalance,
        [&](auto session,const RpcMessage& msg)
    {
        auto req =
            banking::GetBalanceRequest(
                msg.payload.data());

        double bal =
            service.get_balance(req->account_id());

        flatbuffers::FlatBufferBuilder builder;

        auto resp =
            banking::CreateBalanceResponse(builder,bal);

        builder.Finish(resp);

        RpcMessage reply;
        reply.header.method = msg.header.method;
        reply.header.request_id = msg.header.request_id;
        reply.header.size = builder.GetSize();

        reply.payload.assign(
            builder.GetBufferPointer(),
            builder.GetBufferPointer()+builder.GetSize());

        session->send(reply);
    });

    std::cout << "server listening..." << std::endl;
    io.run();
}