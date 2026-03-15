#pragma once

#include <set>
#include <memory>
#include <mutex>

class RpcSession;

class RpcConnectionManager
{
public:

    void start(std::shared_ptr<RpcSession> session)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        sessions_.insert(session);
        session->start();
    }

    void stop(std::shared_ptr<RpcSession> session)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        sessions_.erase(session);
    }

    void stop_all()
    {
        std::lock_guard<std::mutex> lock(mutex_);

        for(auto& s : sessions_)
        {
            // optional close
        }

        sessions_.clear();
    }

    size_t size()
    {
        std::lock_guard<std::mutex> lock(mutex_);
        return sessions_.size();
    }

private:

    std::set<std::shared_ptr<RpcSession>> sessions_;
    std::mutex mutex_;
};