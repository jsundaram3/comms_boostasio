#pragma once

#include "../rpc/rpc_client.h"
#include "../generated/banking_generated.h"

class BankingClientStub
{
    RpcClient& client_;
    uint32_t req_id_=1;

public:

    BankingClientStub(RpcClient& c)
        : client_(c){}

    void get_balance(uint64_t account,
                 RpcClient::ResponseHandler cb)
    {
        flatbuffers::FlatBufferBuilder builder;

        auto req =
            banking::CreateBalanceRequest(builder,account);

        builder.Finish(req);

        RpcMessage msg;

        msg.header.method =
            banking::RpcMethod_GetBalance;

        msg.header.request_id = req_id_++;
        msg.header.size = builder.GetSize();

        msg.payload.assign(
            builder.GetBufferPointer(),
            builder.GetBufferPointer()+builder.GetSize());

        client_.send(msg,cb);
    }   
};