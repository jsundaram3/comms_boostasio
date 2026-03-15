#include <boost/asio.hpp>
#include "../rpc/rpc_client.h"
#include "banking_client_stub.h"
#include <iostream>
#include <memory>
#include <vector>

int main()
{
    try
    {
        boost::asio::io_context io;

        // Shared RpcClient
        auto client = std::make_shared<RpcClient>(io);
        client->connect("127.0.0.1", 9000);

        BankingClientStub banking(*client);

        // List of account IDs to query
        std::vector<int> accounts = {1001, 1002, 1003};

        // Track how many responses are pending
        auto pending_responses = std::make_shared<size_t>(accounts.size());

        for (int account_id : accounts)
        {
            // Async RPC call
            banking.get_balance(
                account_id,
                [pending_responses](const RpcMessage& msg)
                {
                    auto resp =
                        flatbuffers::GetRoot<banking::BalanceResponse>(
                            msg.payload.data());

                    std::cout << "Balance = " << resp->balance() << std::endl;

                    // Decrement pending responses
                    (*pending_responses)--;

                    // Optional: print when all responses are done
                    if (*pending_responses == 0)
                        std::cout << "All responses received." << std::endl;
                });
        }

        // Run io_context until all async operations are done
        io.run();

        // Program exits here when all async callbacks complete
    }
    catch(const std::exception& e)
    {
        std::cout << e.what() << '\n';
    }
}