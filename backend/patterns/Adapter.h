#pragma once
#include "Strategy.h"
#include <sstream>
#include <string>

// [Adapter Pattern] Adaptee (Incompatible Legacy Banking API)
class LegacyBankAPI {
public:
    std::string sendWireTransfer(int amountInCents, const std::string& currency) const {
        std::ostringstream out;
        out << "[LegacyBankAPI] Wire transfer executed: "
            << amountInCents << " cents (" << currency << ").";
        return out.str();
    }
};

// [Adapter Pattern] Adapter (Bridges LegacyBankAPI to IPaymentStrategy)
class LegacyBankAdapter : public IPaymentStrategy {
private:
    LegacyBankAPI legacyBank;

public:
    std::string pay(double amount) const override {
        int cents = static_cast<int>(amount * 100);
        return legacyBank.sendWireTransfer(cents, "EGP");
    }
};
