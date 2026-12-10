#pragma once
#include <memory>
#include <string>

// [Decorator Pattern] Component Interface
class IOrder {
public:
    virtual ~IOrder() = default;
    virtual std::string getDescription() const = 0;
    virtual double getCost() const = 0;
};

// [Decorator Pattern] Concrete Component
class BaseOrder : public IOrder {
private:
    std::string description;
    double cost;

public:
    BaseOrder(std::string desc, double cost)
        : description(std::move(desc)), cost(cost) {}

    std::string getDescription() const override { return description; }
    double getCost() const override { return cost; }
};

// [Decorator Pattern] Base Decorator
class OrderDecorator : public IOrder {
protected:
    std::unique_ptr<IOrder> wrappedOrder;

public:
    explicit OrderDecorator(std::unique_ptr<IOrder> order)
        : wrappedOrder(std::move(order)) {}
};

// [Decorator Pattern] Concrete Decorator (Express Shipping)
class ExpressShipping : public OrderDecorator {
public:
    explicit ExpressShipping(std::unique_ptr<IOrder> order)
        : OrderDecorator(std::move(order)) {}

    std::string getDescription() const override {
        return wrappedOrder->getDescription() + " + Express Shipping";
    }

    double getCost() const override {
        return wrappedOrder->getCost() + 50.0;
    }
};

// [Decorator Pattern] Concrete Decorator (Gift Wrap)
class GiftWrap : public OrderDecorator {
public:
    explicit GiftWrap(std::unique_ptr<IOrder> order)
        : OrderDecorator(std::move(order)) {}

    std::string getDescription() const override {
        return wrappedOrder->getDescription() + " + Gift Wrap";
    }

    double getCost() const override {
        return wrappedOrder->getCost() + 30.0;
    }
};

// [Decorator Pattern] Concrete Decorator (Shipping Insurance)
class Insurance : public OrderDecorator {
public:
    explicit Insurance(std::unique_ptr<IOrder> order)
        : OrderDecorator(std::move(order)) {}

    std::string getDescription() const override {
        return wrappedOrder->getDescription() + " + Shipping Insurance";
    }

    double getCost() const override {
        return wrappedOrder->getCost() + 25.0;
    }
};
