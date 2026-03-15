#pragma once

class BankingService
{
public:

    virtual double get_balance(uint64_t account)=0;

    virtual bool transfer(uint64_t from,
                          uint64_t to,
                          double amount)=0;
};