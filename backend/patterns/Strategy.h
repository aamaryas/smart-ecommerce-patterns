#pragma once
#include <iomanip>
#include <memory>
#include <sstream>
#include <string>

using namespace std;

// [Strategy Pattern] Strategy Interface
class IPaymentStrategy {
public:
    virtual ~IPaymentStrategy() = default;
    virtual string pay(double amount) const = 0;
};

// [Strategy Pattern] Concrete Strategy (Credit Card)
class CreditCardPayment : public IPaymentStrategy {
public:
    string pay(double amount) const override {
        ostringstream out;
        out << fixed << setprecision(2)
            << "Paid " << amount << " EGP via Credit Card (Visa/Mastercard).";
        return out.str();
    }
};

// [Strategy Pattern] Concrete Strategy (Vodafone Cash)
class VodafoneCashPayment : public IPaymentStrategy {
public:
    string pay(double amount) const override {
        ostringstream out;
        out << fixed << setprecision(2)
            << "Paid " << amount << " EGP via Vodafone Cash Wallet.";
        return out.str();
    }
};

// [Strategy Pattern] Concrete Strategy (Cash on Delivery)
class CashOnDeliveryPayment : public IPaymentStrategy {
public:
    string pay(double amount) const override {
        ostringstream out;
        out << fixed << setprecision(2)
            << "Order confirmed for " << amount << " EGP via Cash on Delivery.";
        return out.str();
    }
};

// [Strategy Pattern] Context
class CheckoutContext {
private:
    unique_ptr<IPaymentStrategy> strategy;

public:
    void setStrategy(unique_ptr<IPaymentStrategy> newStrategy) {
        strategy = move(newStrategy);
    }

    string executePayment(double amount) const {
        if (!strategy) {
            return "No payment strategy selected.";
        }
        return strategy->pay(amount);
    }
};
