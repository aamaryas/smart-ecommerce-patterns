#pragma once
#include <memory>
#include <string>

using namespace std;

// [Decorator Pattern] Component Interface
class IOrder {
public:
    virtual ~IOrder() = default;
    virtual string getDescription() const = 0;
    virtual double getCost() const = 0;
};

// [Decorator Pattern] Concrete Component
class BaseOrder : public IOrder {
private:
    string description;
    double cost;

public:
    BaseOrder(string desc, double cost)
        : description(move(desc)), cost(cost) {}

    string getDescription() const override { return description; }
    double getCost() const override { return cost; }
};

// [Decorator Pattern] Base Decorator
class OrderDecorator : public IOrder {
protected:
    unique_ptr<IOrder> wrappedOrder;

public:
    explicit OrderDecorator(unique_ptr<IOrder> order)
        : wrappedOrder(move(order)) {}
};

// [Decorator Pattern] Concrete Decorator (Express Shipping)
class ExpressShipping : public OrderDecorator {
public:
    explicit ExpressShipping(unique_ptr<IOrder> order)
        : OrderDecorator(move(order)) {}

    string getDescription() const override {
        return wrappedOrder->getDescription() + " + Express Shipping";
    }

    double getCost() const override {
        return wrappedOrder->getCost() + 50.0;
    }
};

// [Decorator Pattern] Concrete Decorator (Gift Wrap)
class GiftWrap : public OrderDecorator {
public:
    explicit GiftWrap(unique_ptr<IOrder> order)
        : OrderDecorator(move(order)) {}

    string getDescription() const override {
        return wrappedOrder->getDescription() + " + Gift Wrap";
    }

    double getCost() const override {
        return wrappedOrder->getCost() + 30.0;
    }
};

// [Decorator Pattern] Concrete Decorator (Shipping Insurance)
class Insurance : public OrderDecorator {
public:
    explicit Insurance(unique_ptr<IOrder> order)
        : OrderDecorator(move(order)) {}

    string getDescription() const override {
        return wrappedOrder->getDescription() + " + Shipping Insurance";
    }

    double getCost() const override {
        return wrappedOrder->getCost() + 25.0;
    }
};
