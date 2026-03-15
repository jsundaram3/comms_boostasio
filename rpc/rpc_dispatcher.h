#pragma once

#include <unordered_map>
#include <functional>
#include <memory>
#include "rpc_message.h"

class RpcSession;

class RpcDispatcher
{
public:

    using Handler =
        std::function<void(
            std::shared_ptr<RpcSession>,
            const RpcMessage&)>;

    void register_handler(uint16_t method, Handler h)
    {
        handlers_[method] = h;
    }

    void dispatch(std::shared_ptr<RpcSession> session,
                  const RpcMessage& msg)
    {
        auto it = handlers_.find(msg.header.method);

        if(it != handlers_.end())
            it->second(session,msg);
    }

private:

    std::unordered_map<uint16_t,Handler> handlers_;
};