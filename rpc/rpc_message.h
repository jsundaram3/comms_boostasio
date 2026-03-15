#pragma once
#include "rpc_header.h"
#include <vector>

struct RpcMessage
{
    RpcHeader header;
    std::vector<uint8_t> payload;

    std::vector<uint8_t> serialize() const
    {
        std::vector<uint8_t> data(sizeof(RpcHeader) + payload.size());

        memcpy(data.data(), &header, sizeof(header));
        memcpy(data.data()+sizeof(header),
               payload.data(),
               payload.size());

        return data;
    }
};