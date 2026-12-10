#pragma once
#include <iomanip>
#include <memory>
#include <sstream>
#include <string>

// [Strategy Pattern] Strategy Interface
class IPaymentStrategy {
public:
    virtual ~IPaymentStrategy() = default;
    virtual std::string pay(double amount) const = 0;
};

// [Strategy Pattern] Concrete Strategy (Credit Card)
class CreditCardPayment : public IPaymentStrategy {
public:
    std::string pay(double amount) const override {
        std::ostringstream out;
        out << std::fixed << std::setprecision(2)
            << "Paid " << amount << " EGP via Credit Card (Visa/Mastercard).";
        return out.str();
    }
};

// [Strategy Pattern] Concrete Strategy (Vodafone Cash)
class VodafoneCashPayment : public IPaymentStrategy {
public:
    std::string pay(double amount) const override {
        std::ostringstream out;
        out << std::fixed << std::setprecision(2)
            << "Paid " << amount << " EGP via Vodafone Cash Wallet.";
        return out.str();
    }
};

// [Strategy Pattern] Concrete Strategy (Cash on Delivery)
class CashOnDeliveryPayment : public IPaymentStrategy {
public:
    std::string pay(double amount) const override {
        std::ostringstream out;
        out << std::fixed << std::setprecision(2)
            << "Order confirmed for " << amount << " EGP via Cash on Delivery.";
        return out.str();
    }
};

// [Strategy Pattern] Context
class CheckoutContext {
private:
    std::unique_ptr<IPaymentStrategy> strategy;

public:
    void setStrategy(std::unique_ptr<IPaymentStrategy> newStrategy) {
        strategy = std::move(newStrategy);
    }

    std::string executePayment(double amount) const {
        if (!strategy) {
            return "No payment strategy selected.";
        }
        return strategy->pay(amount);
    }
};
