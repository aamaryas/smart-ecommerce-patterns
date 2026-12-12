# Project Report: Smart E-Commerce & Checkout Engine

---

## 1. Title Page & Team Information

| Field | Details |
|---|---|
| **Title** | Smart E-Commerce & Checkout Engine |
| **Course Name** | SET 412 : Software Design Patterns |
| **Supervised By** | Dr. Marwa Ahmed & ENG. Rahma Ali |
| **Faculty & University** | Faculty of Software Engineering and Technology, Egyptian Chinese University (ECU) |
| **Academic Year** | 2026/2027 |
| **Repository URL** | https://github.com/aamaryas/smart-ecommerce-patterns |
| **Implementation Stack** | C++17 (`cpp-httplib`, `nlohmann/json`, `libcurl`), Vanilla HTML5/CSS3/ES6, Docker |

### Team Members

| Student Name | Student ID |
| :--- | :--- |
| **Amar Yasser** | `-` |
| **Abdallah Mohamed** | `-` |
| **Abdelrahman Ahmed** | `-` |
| **Yassin Salah** | `-` |

---

## 2. Problem Description

Modern e-commerce checkout pipelines face four recurring software engineering challenges that quickly degrade into rigid, unmaintainable code when implemented procedurally:

1. **Combinatorial Service Add-Ons:** Customers frequently combine optional fulfillment and protection services (such as Express Shipping, Gift Wrap, and Shipping Insurance) on top of a base order. Modeling every combination via static subclasses causes an exponential class explosion ($2^N$ subclasses for $N$ options).
2. **Multiple Payment Gateways:** An online storefront must support diverse payment workflows (Credit Card, Vodafone Cash mobile wallet, Cash on Delivery) that share the same checkout trigger (`pay`) while executing different business logic. Hard-coding conditional branches (`if/else` or `switch`) inside the checkout controller violates the Open-Closed Principle.
3. **Incompatible Legacy Banking APIs:** Enterprise systems often integrate third-party or legacy banking gateways whose method signatures and data representations differ from modern interfaces—for example, requiring integer minor units (cents) and a currency code rather than floating-point totals.
4. **Tightly Coupled Side Effects on Order Transitions:** Placing an order or advancing its fulfillment state (`Placed` -> `Shipped` -> `Delivered`) must notify multiple independent parties: sending a transactional email to the customer and recording an audit event for operations administrators. Embedding SMTP networking and admin logging directly inside order-state setters creates tight coupling and prevents adding new notification channels cleanly.

---

## 3. Application Overview

**Smart E-Commerce & Checkout Engine** (branded in the UI as **NovaTech Store**) is a containerized web application that solves these four challenges using Gang of Four (GoF) design patterns in C++17, exposed over a JSON REST API and paired with two zero-dependency web interfaces.

### Core Features

- **Role-Based Customer & Admin Authentication (`/api/register`, `/api/login`):** In-memory account registration and credential validation returning a `role` (`"admin"` for `amxamrxya@gmail.com`, `"customer"` otherwise) with `localStorage` session persistence and automatic role-based routing.
- **Interactive Storefront (`/`):** Displays the product catalog with live cart subtotaling, optional delivery/protection add-ons (`Express Shipping +50.00 EGP`, `Gift Wrap +30.00 EGP`, `Shipping Insurance +25.00 EGP`), four payment methods, and a **Your Orders** panel featuring a 3-step fulfillment stepper (`Placed` -> `Shipped` -> `Delivered`).
- **Role-Protected Admin Portal (`/admin.html`):** Executive operations console displaying total orders, gross revenue (EGP), delivered order counts, an order management table (`Mark Shipped`, `Mark Delivered`), a **Catalog Management** panel (Add & Remove products dynamically), and a live operations activity log.
- **Real TLS SMTP Notifications:** When an order is placed or updated, the backend dispatches a real STARTTLS email (`smtp.gmail.com:587`) to the customer's registered email address via `libcurl` with fail-safe error handling.
- **Docker Containerization:** Containerized `Dockerfile` (`ubuntu:24.04`, `g++`, `libcurl4-openssl-dev`, `ca-certificates`) and `docker-compose.yml` configured via `.env`.

### REST API Summary

| Method | Endpoint | Purpose |
|---|---|---|
| `GET` | `/api/products` | Returns the active product catalog (`id`, `name`, `category`, `price`). |
| `POST` | `/api/register` | Registers a customer account (`name`, `email`, `password`) and returns user info with `role`. |
| `POST` | `/api/login` | Authenticates an existing account (`email`, `password`) and returns user info with `role`. |
| `POST` | `/api/checkout` | Composes order add-ons, executes payment, creates order subject, and dispatches initial `Placed` notifications. |
| `GET` | `/api/orders?email=...` | Lists orders belonging to the signed-in customer. |
| `GET` | `/api/admin/orders` | Returns all orders across customers and the full `AdminNotifier` activity log. |
| `POST` | `/api/admin/products` | Adds a new product (`name`, `category`, `price`) to the in-memory catalog, logs the action, and returns HTTP `201`. |
| `DELETE` | `/api/admin/products/<id>` | Removes a product by ID from the catalog, logs the removal, and returns HTTP `200` (or `404` if not found). |
| `POST` | `/api/order/status` | Advances order state (`Placed` -> `Shipped` -> `Delivered`) and triggers all attached observers. |

---

## 4. Selected Design Patterns

To achieve **low coupling**, **high cohesion**, and adherence to the **Open-Closed Principle**, the backend implements four GoF design patterns inside `backend/patterns/`:

1. **Decorator Pattern (Structural — `Decorator.h`):** Wraps a core `BaseOrder` dynamically at runtime with one or more concrete decorators (`ExpressShipping`, `GiftWrap`, `Insurance`), accumulating both description text and total cost transparently through the shared `IOrder` interface.
2. **Strategy Pattern (Behavioral — `Strategy.h`):** Defines a common `IPaymentStrategy` family of payment algorithms (`CreditCardPayment`, `VodafoneCashPayment`, `CashOnDeliveryPayment`) that `CheckoutContext` executes interchangeably at runtime.
3. **Adapter Pattern (Structural — `Adapter.h`):** Wraps an incompatible `LegacyBankAPI` inside `LegacyBankAdapter`, translating `IPaymentStrategy::pay(double amount)` into `sendWireTransfer(int amountInCents, const std::string& currency)`.
4. **Observer Pattern (Behavioral — `Observer.h`):** Establishes a one-to-many dependency between `OrderSubject` and concrete `IObserver` subscribers (`CustomerNotifier` for SMTP email delivery and `AdminNotifier` for dashboard audit logs).

---

## 5. Design Problems Solved

| Pattern | Design Problem Addressed | Naive Anti-Pattern Avoided | Pattern Solution in This Project |
|---|---|---|---|
| **Decorator** | Dynamically attaching arbitrary combinations of optional services to an order without modifying core order logic. | Subclass explosion (`ExpressGiftOrder`, `ExpressInsuredOrder`, `ExpressGiftInsuredOrder`, ...). | `OrderDecorator` wraps `std::unique_ptr<IOrder>` recursively, adding each selected fee and label cleanly at runtime. |
| **Strategy** | Supporting multiple interchangeable payment behaviors without coupling checkout logic to concrete implementations. | Monolithic `if/else` payment processing inside `POST /api/checkout` that grows with every new payment provider. | `CheckoutContext` delegates `executePayment(double)` to an injected `IPaymentStrategy` instance. |
| **Adapter** | Integrating an existing banking API whose signature (`int amountInCents, string currency`) is incompatible with `IPaymentStrategy`. | Rewriting `LegacyBankAPI` (often third-party/immutable) or polluting `CheckoutContext` with special-case unit conversions. | `LegacyBankAdapter` implements `IPaymentStrategy`, converts EGP to cents (`static_cast<int>(amount * 100)`), and delegates to `LegacyBankAPI`. |
| **Observer** | Broadcasting order status updates (`Placed`, `Shipped`, `Delivered`) to multiple independent channels with zero tight coupling. | Calling SMTP mail functions and admin logging directly inside order state setters. | `OrderSubject::setStatus()` iterates through attached `IObserver` instances (`CustomerNotifier`, `AdminNotifier`) uniformly. |

---

## 6. Pattern Components and Roles

### 6.1 Decorator Pattern (`backend/patterns/Decorator.h`)

| Class | GoF Role | Responsibility |
|---|---|---|
| `IOrder` | Component Interface | Declares `getDescription()` and `getCost()` implemented by both base orders and decorators. |
| `BaseOrder` | Concrete Component | Stores the base cart item summary (`description`) and subtotal (`cost`). |
| `OrderDecorator` | Base Decorator | Holds `std::unique_ptr<IOrder> wrappedOrder` and shares the `IOrder` contract. |
| `ExpressShipping` | Concrete Decorator | Appends `" + Express Shipping"` and adds `50.0` EGP to `wrappedOrder->getCost()`. |
| `GiftWrap` | Concrete Decorator | Appends `" + Gift Wrap"` and adds `30.0` EGP to `wrappedOrder->getCost()`. |
| `Insurance` | Concrete Decorator | Appends `" + Shipping Insurance"` and adds `25.0` EGP to `wrappedOrder->getCost()`. |

### 6.2 Strategy Pattern (`backend/patterns/Strategy.h`)

| Class | GoF Role | Responsibility |
|---|---|---|
| `IPaymentStrategy` | Strategy Interface | Declares `pay(double amount) const` returning a payment confirmation string. |
| `CreditCardPayment` | Concrete Strategy | Formats and processes Visa/Mastercard payments. |
| `VodafoneCashPayment` | Concrete Strategy | Formats and processes mobile wallet payments. |
| `CashOnDeliveryPayment` | Concrete Strategy | Confirms pay-at-door orders. |
| `CheckoutContext` | Context | Stores `std::unique_ptr<IPaymentStrategy>`, exposes `setStrategy(...)` and `executePayment(double)`. |

### 6.3 Adapter Pattern (`backend/patterns/Adapter.h`)

| Class | GoF Role | Responsibility |
|---|---|---|
| `LegacyBankAPI` | Adaptee | Provides incompatible `sendWireTransfer(int amountInCents, const std::string& currency) const`. |
| `LegacyBankAdapter` | Adapter | Inherits `IPaymentStrategy`, wraps `LegacyBankAPI`, converts `double` EGP into `int` cents, and invokes `sendWireTransfer(cents, "EGP")`. |

### 6.4 Observer Pattern (`backend/patterns/Observer.h`)

| Class | GoF Role | Responsibility |
|---|---|---|
| `IObserver` | Observer Interface | Declares `update(const std::string& orderId, const std::string& status) const`. |
| `CustomerNotifier` | Concrete Observer | Stores `customerName` and `customerEmail`; sends a real STARTTLS SMTP email via `sendSmtpEmail()` on status updates. |
| `AdminNotifier` | Concrete Observer | Generates structured audit log messages (`[Admin Log] Order <id> logged with status: <status>`). |
| `OrderSubject` | Subject | Maintains `orderId`, `status`, and `std::vector<std::shared_ptr<IObserver>>`; exposes `attach(...)` and `setStatus(...)`. |

---

## 7. UML Class Diagram

The diagram below models all four patterns and their exact C++17 classes, fields, methods, and relationships (`docs/uml-class-diagram.mmd`).

```mermaid
classDiagram
    direction TB

    class IOrder {
        <<interface>>
        +getDescription() string*
        +getCost() double*
    }
    class BaseOrder {
        -description: string
        -cost: double
        +BaseOrder(desc: string, cost: double)
        +getDescription() string
        +getCost() double
    }
    class OrderDecorator {
        <<abstract>>
        #wrappedOrder: unique_ptr~IOrder~
        +OrderDecorator(order: unique_ptr~IOrder~)
    }
    class ExpressShipping {
        +ExpressShipping(order: unique_ptr~IOrder~)
        +getDescription() string
        +getCost() double
    }
    class GiftWrap {
        +GiftWrap(order: unique_ptr~IOrder~)
        +getDescription() string
        +getCost() double
    }
    class Insurance {
        +Insurance(order: unique_ptr~IOrder~)
        +getDescription() string
        +getCost() double
    }

    IOrder <|.. BaseOrder : implements
    IOrder <|.. OrderDecorator : implements
    OrderDecorator o--> "1" IOrder : wraps
    OrderDecorator <|-- ExpressShipping : extends
    OrderDecorator <|-- GiftWrap : extends
    OrderDecorator <|-- Insurance : extends

    class CheckoutContext {
        -strategy: unique_ptr~IPaymentStrategy~
        +setStrategy(newStrategy: unique_ptr~IPaymentStrategy~) void
        +executePayment(amount: double) string
    }
    class IPaymentStrategy {
        <<interface>>
        +pay(amount: double) string*
    }
    class CreditCardPayment {
        +pay(amount: double) string
    }
    class VodafoneCashPayment {
        +pay(amount: double) string
    }
    class CashOnDeliveryPayment {
        +pay(amount: double) string
    }
    class LegacyBankAPI {
        +sendWireTransfer(amountInCents: int, currency: string) string
    }
    class LegacyBankAdapter {
        -legacyBank: LegacyBankAPI
        +pay(amount: double) string
    }

    CheckoutContext o--> "1" IPaymentStrategy : delegates to
    IPaymentStrategy <|.. CreditCardPayment : implements
    IPaymentStrategy <|.. VodafoneCashPayment : implements
    IPaymentStrategy <|.. CashOnDeliveryPayment : implements
    IPaymentStrategy <|.. LegacyBankAdapter : implements
    LegacyBankAdapter *--> "1" LegacyBankAPI : adapts

    class OrderSubject {
        -orderId: string
        -status: string
        -observers: vector~shared_ptr~IObserver~~
        +OrderSubject(id: string)
        +attach(observer: shared_ptr~IObserver~) void
        +setStatus(newStatus: string) vector~string~
        +getOrderId() string
        +getStatus() string
    }
    class IObserver {
        <<interface>>
        +update(orderId: string, status: string) string*
    }
    class CustomerNotifier {
        -customerName: string
        -customerEmail: string
        +CustomerNotifier(name: string, email: string)
        +update(orderId: string, status: string) string
    }
    class AdminNotifier {
        +update(orderId: string, status: string) string
    }

    OrderSubject o--> "*" IObserver : notifies
    IObserver <|.. CustomerNotifier : implements
    IObserver <|.. AdminNotifier : implements
```

---

## 8. Implementation

### 8.1 Decorator Pattern (`backend/patterns/Decorator.h`)

`BaseOrder` holds the initial cart summary and subtotal. Each decorator wraps `std::unique_ptr<IOrder>` via move semantics, delegating to `wrappedOrder` and adding its own service label and fee:

```cpp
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
```

### 8.2 Strategy & Adapter Patterns (`backend/patterns/Strategy.h`, `backend/patterns/Adapter.h`)

`CheckoutContext` depends solely on `IPaymentStrategy`. `LegacyBankAdapter` implements `IPaymentStrategy` so `CheckoutContext` invokes the legacy banking API without knowing about integer cent conversion:

```cpp
// [Strategy Pattern] Context
class CheckoutContext {
private:
    std::unique_ptr<IPaymentStrategy> strategy;

public:
    void setStrategy(std::unique_ptr<IPaymentStrategy> newStrategy) {
        strategy = std::move(newStrategy);
    }

    std::string executePayment(double amount) const {
        if (!strategy) return "No payment strategy selected.";
        return strategy->pay(amount);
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
```

### 8.3 Observer Pattern & TLS SMTP (`backend/patterns/Observer.h`)

`OrderSubject::setStatus()` updates order state and notifies every subscribed `IObserver`. `CustomerNotifier` invokes `sendSmtpEmail()` using `libcurl` over STARTTLS (`CURLOPT_USE_SSL = CURLUSESSL_ALL`) and logs any network failure safely to `std::cerr`:

```cpp
// [Observer Pattern] Concrete Observer (Customer Email Notifier)
class CustomerNotifier : public IObserver {
private:
    std::string customerName;
    std::string customerEmail;

public:
    CustomerNotifier(std::string name, std::string email)
        : customerName(std::move(name)), customerEmail(std::move(email)) {}

    std::string update(const std::string& orderId, const std::string& status) const override {
        std::string subject = "NovaTech Order " + orderId + " - " + status;
        std::string body = "Hello " + customerName + ",\n\nYour order " + orderId +
                           " status is now: " + status + ".\n\nThank you for shopping at NovaTech Store.";
        bool sent = sendSmtpEmail(customerEmail, customerName, subject, body);
        return std::string(sent ? "[Email Sent to " : "[Email Failed for ") +
               customerEmail + "] Order " + orderId + " status: " + status;
    }
};
```

### 8.4 Checkout & Status Orchestration (`backend/main.cpp`)

Inside `POST /api/checkout`, the server composes the three behavioral/structural stages in sequence before returning the JSON receipt:

```cpp
// 1. Decorate base order with selected add-ons
std::unique_ptr<IOrder> order = std::make_unique<BaseOrder>(desc, baseCost);
if (addons.value("expressShipping", false)) order = std::make_unique<ExpressShipping>(std::move(order));
if (addons.value("giftWrap", false))        order = std::make_unique<GiftWrap>(std::move(order));
if (addons.value("insurance", false))       order = std::make_unique<Insurance>(std::move(order));

// 2. Select payment strategy (or Adapter) and execute payment
CheckoutContext checkout;
if (method == "credit_card")        checkout.setStrategy(std::make_unique<CreditCardPayment>());
else if (method == "vodafone_cash") checkout.setStrategy(std::make_unique<VodafoneCashPayment>());
else if (method == "cod")           checkout.setStrategy(std::make_unique<CashOnDeliveryPayment>());
else if (method == "legacy_bank")   checkout.setStrategy(std::make_unique<LegacyBankAdapter>());
std::string paymentResult = checkout.executePayment(order->getCost());

// 3. Attach observers and broadcast initial "Placed" event
subject = std::make_shared<OrderSubject>(orderId);
subject->attach(std::make_shared<CustomerNotifier>(customerName, customerEmail));
subject->attach(std::make_shared<AdminNotifier>());
std::vector<std::string> notifications = subject->setStatus("Placed");
```

---

## 9. Component Interaction

### 9.1 End-to-End Runtime Sequence

```mermaid
sequenceDiagram
    actor Customer
    actor Admin
    participant Server as C++ REST Server (main.cpp)
    participant Order as IOrder / Decorators
    participant Context as CheckoutContext
    participant Adapter as LegacyBankAdapter / LegacyBankAPI
    participant Subject as OrderSubject
    participant CustObs as CustomerNotifier (SMTP)
    participant AdminObs as AdminNotifier

    Customer->>Server: POST /api/checkout (items, addons, legacy_bank)
    Server->>Order: new BaseOrder -> wrap ExpressShipping / GiftWrap / Insurance
    Order-->>Server: finalDesc, totalCost
    Server->>Context: setStrategy(LegacyBankAdapter)
    Server->>Context: executePayment(totalCost)
    Context->>Adapter: pay(totalCost) -> sendWireTransfer(cents, "EGP")
    Adapter-->>Server: paymentResult
    Server->>Subject: attach(CustomerNotifier, AdminNotifier)
    Server->>Subject: setStatus("Placed")
    Subject->>CustObs: update(orderId, "Placed")
    CustObs-->>Subject: "[Email Sent to ...]"
    Subject->>AdminObs: update(orderId, "Placed")
    AdminObs-->>Subject: "[Admin Log] ..."
    Server-->>Customer: 200 OK JSON Receipt

    Admin->>Server: POST /api/order/status (orderId, "Shipped")
    Server->>Subject: setStatus("Shipped")
    Subject->>CustObs: update(orderId, "Shipped")
    Subject->>AdminObs: update(orderId, "Shipped")
    Server-->>Admin: 200 OK Updated Status & Logs
```

1. **Checkout Request (`POST /api/checkout`):** The storefront sends the customer's identity, cart items, add-on flags, and selected payment method. `main.cpp` calculates the base subtotal, wraps `BaseOrder` in the requested decorators, executes payment through `CheckoutContext` (which treats `LegacyBankAdapter` identically to native strategies), instantiates `OrderSubject` with `CustomerNotifier` and `AdminNotifier`, and invokes `setStatus("Placed")`.
2. **Fulfillment Transition (`POST /api/order/status`):** When an administrator clicks **Mark Shipped** or **Mark Delivered** on `/admin.html`, `main.cpp` locates the stored `OrderSubject` by `orderId` and invokes `setStatus(status)`. Both observers react automatically—delivering a real TLS email to the customer and appending an entry to `adminActivityLog`.

---

## 10. Benefits of Using the Patterns & Conclusion

### 10.1 Architectural Evaluation (Without vs. With Patterns)

| Quality Attribute | Without Design Patterns | With GoF Patterns Applied |
|---|---|---|
| **Flexibility** | Fixed combinations of shipping/wrap/insurance require rewriting order constructors. | Decorators stack in any combination dynamically at runtime. |
| **Extensibility (OCP)** | Adding a new add-on, payment gateway, or notification channel requires editing core checkout code. | Adding a new decorator (`DiscountDecorator`), strategy (`ApplePayPayment`), or observer (`SlackNotifier`) requires zero changes to `BaseOrder`, `CheckoutContext`, or `OrderSubject`. |
| **Low Coupling** | Checkout handler directly imports legacy bank math, SMTP networking, and admin log formatting. | `main.cpp` interacts exclusively with abstract interfaces (`IOrder`, `IPaymentStrategy`, `IObserver`). |
| **High Cohesion** | One monolithic checkout function handles pricing, currency conversion, payment, and emails. | Each header isolates one single-responsibility concern in 15-30 lines per class. |
| **Reusability** | Payment and notification logic are bound to specific HTTP endpoints. | `Decorator.h`, `Strategy.h`, `Adapter.h`, and `Observer.h` are pure C++17 headers reusable in CLI, desktop, or microservice targets. |

### 10.2 Conclusion

The **Smart E-Commerce & Checkout Engine** demonstrates how combining **Decorator**, **Strategy**, **Adapter**, and **Observer** transforms a multi-concern e-commerce workflow into modular, textbook-clean C++17 components. Each pattern solves a distinct structural or behavioral challenge while keeping classes concise, decoupled, and ready for real-world deployment via Docker and TLS SMTP.
