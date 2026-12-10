# Smart E-Commerce & Checkout Engine — Specification

## Overview
A defense-ready university course project demonstrating four classic Gang of Four (GoF) Design Patterns in C++17, exposed via a lightweight REST API and a minimalist Vanilla HTML/CSS/JS web interface.

## Architecture
- **Backend:** C++17 (`cpp-httplib` + `nlohmann/json`) serving static files and JSON endpoints on `http://localhost:8080`.
- **Frontend:** Vanilla HTML5, CSS3, and ES6 JavaScript (`fetch` API), zero frameworks, zero emojis.

## Design Patterns
1. **Decorator (`backend/patterns/Decorator.h`):** Dynamically adds shipping/service add-ons (`ExpressShipping` +50 EGP, `GiftWrap` +30 EGP, `Insurance` +25 EGP) to a `BaseOrder`.
2. **Strategy (`backend/patterns/Strategy.h`):** Encapsulates interchangeable payment algorithms (`CreditCardPayment`, `VodafoneCashPayment`, `CashOnDeliveryPayment`) inside `CheckoutContext`.
3. **Adapter (`backend/patterns/Adapter.h`):** Adapts `LegacyBankAPI::sendWireTransfer(int amountInCents, const std::string& currency)` to `IPaymentStrategy::pay(double amount)` via `LegacyBankAdapter`.
4. **Observer (`backend/patterns/Observer.h`):** Notifies `CustomerNotifier` and `AdminNotifier` whenever `OrderSubject::setStatus` changes order state (`Placed` -> `Shipped` -> `Delivered`).

## REST API Contract
- `GET /api/products` -> `[{ id, name, price }]`
- `POST /api/checkout` -> `{ items: [{ id, quantity }], addons: { expressShipping, giftWrap, insurance }, paymentMethod }` -> `{ orderId, description, totalCost, paymentResult, status, notifications }`
- `POST /api/order/status` -> `{ orderId, status }` -> `{ orderId, status, notifications }`
