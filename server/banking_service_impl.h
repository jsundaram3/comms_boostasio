#pragma once

#include "banking_service.h"
#include <iostream>

class BankingServiceImpl : public BankingService
{
public:

    double get_balance(uint64_t account) override
    {
        std::cout<<"balance request "<<account<<std::endl;
        return 9000.0;
    }

    bool transfer(uint64_t from,
                  uint64_t to,
                  double amount) override
    {
        std::cout<<"transfer "<<amount<<std::endl;
        return true;
    }
};