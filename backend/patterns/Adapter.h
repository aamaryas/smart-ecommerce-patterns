#pragma once
#include "Strategy.h"
#include <sstream>
#include <string>

using namespace std;

// [Adapter Pattern] Adaptee (Incompatible Legacy Banking API)
class LegacyBankAPI {
public:
    string sendWireTransfer(int amountInCents, const string& currency) const {
        ostringstream out;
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
    string pay(double amount) const override {
        int cents = static_cast<int>(amount * 100);
        return legacyBank.sendWireTransfer(cents, "EGP");
    }
};
