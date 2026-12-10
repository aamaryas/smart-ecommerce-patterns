# NovaTech Store (Smart E-Commerce & Checkout Engine)

A Dockerized C++17 and Vanilla HTML/CSS/JS e-commerce storefront and admin portal with real SMTP email notifications via Mailpit.

## Architecture & Design Patterns (`backend/patterns/`)
1. **Decorator (`Decorator.h`)** — Dynamically wraps `BaseOrder` with `ExpressShipping` (+50 EGP), `GiftWrap` (+30 EGP), and `Insurance` (+25 EGP).
2. **Strategy (`Strategy.h`)** — Swaps payment methods (`CreditCardPayment`, `VodafoneCashPayment`, `CashOnDeliveryPayment`) at runtime via `CheckoutContext`.
3. **Adapter (`Adapter.h`)** — `LegacyBankAdapter` bridges `LegacyBankAPI::sendWireTransfer(int cents, const std::string& currency)` to `IPaymentStrategy::pay(double amount)`.
4. **Observer (`Observer.h`)** — `OrderSubject` notifies `CustomerNotifier` (dispatches real SMTP emails via `libcurl`) and `AdminNotifier` (logs to the Admin Activity feed) on status transitions (`Placed` -> `Shipped` -> `Delivered`).

## Run with Docker Compose
From the `smart-ecommerce-patterns/` directory:

```powershell
docker compose up --build -d
```

### Application URLs
- **Storefront:** http://localhost:8080
- **Admin Dashboard:** http://localhost:8080/admin.html
- **Email Inbox (Mailpit):** http://localhost:8025

To stop the containers:
```powershell
docker compose down
```

## Third-Party Credits
- `yhirose/cpp-httplib` (MIT License) — Single-header C++ HTTP server
- `nlohmann/json` (MIT License) — Single-header C++ JSON library
- `axllent/mailpit` (MIT License) — Local SMTP testing server and web inbox
