# Smart E-Commerce & Checkout Engine

![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?style=flat-square&logo=cplusplus&logoColor=white)
![Docker](https://img.shields.io/badge/Docker-Containerized-2496ED?style=flat-square&logo=docker&logoColor=white)
![REST API](https://img.shields.io/badge/API-REST%20JSON-1E40AF?style=flat-square)
![SMTP/TLS](https://img.shields.io/badge/SMTP-STARTTLS-0F766E?style=flat-square)
![GoF Design Patterns](https://img.shields.io/badge/Architecture-GoF%20Patterns-374151?style=flat-square)

A containerized C++17 e-commerce checkout engine and storefront built around four Gang of Four (GoF) design patterns with real-time TLS SMTP notifications.  
The service exposes a JSON REST API and serves both a customer-facing storefront (`/`) and an operations admin portal (`/admin.html`) on port `8080`.

---

## System Architecture

- **Backend Runtime:** Single-binary C++17 HTTP server powered by `cpp-httplib` and `nlohmann/json`, compiled on `ubuntu:24.04` with `libcurl4-openssl-dev` and `ca-certificates`.
- **Transactional Email Delivery:** `CustomerNotifier` dispatches order confirmation and shipment status emails over STARTTLS (`CURLOPT_USE_SSL = CURLUSESSL_ALL`) using `libcurl`.
- **Web Clients:** Zero-dependency Vanilla HTML5/CSS3/ES6 interfaces served directly by the backend:
  - **Customer Storefront (`/`):** Account registration/sign-in, product catalog, delivery & protection add-ons, payment selection, and order status tracking.
  - **Admin Portal (`/admin.html`):** Executive revenue metrics, order lifecycle management (`Placed` -> `Shipped` -> `Delivered`), and live audit log feed.

---

## Design Patterns Architecture

| Pattern | Header File | Key Classes | Architectural Role |
|---|---|---|---|
| **Decorator** | `backend/patterns/Decorator.h` | `IOrder`, `BaseOrder`, `OrderDecorator`, `ExpressShipping`, `GiftWrap`, `Insurance` | **Open-Closed Principle:** Composes optional shipping and protection add-ons dynamically at runtime without modifying `BaseOrder`. |
| **Strategy** | `backend/patterns/Strategy.h` | `IPaymentStrategy`, `CreditCardPayment`, `VodafoneCashPayment`, `CashOnDeliveryPayment`, `CheckoutContext` | **Low Coupling:** Decouples checkout execution from concrete payment algorithms so payment providers swap cleanly at runtime. |
| **Adapter** | `backend/patterns/Adapter.h` | `LegacyBankAPI`, `LegacyBankAdapter` | **Interface Compatibility:** Converts decimal currency totals into integer minor units (cents) and adapts `sendWireTransfer` to `IPaymentStrategy::pay`. |
| **Observer** | `backend/patterns/Observer.h` | `IObserver`, `CustomerNotifier`, `AdminNotifier`, `OrderSubject` | **High Cohesion:** Separates order state transitions from side effects, broadcasting updates to SMTP email and admin audit subscribers. |

```mermaid
classDiagram
    direction TB

    class IOrder {
        <<interface>>
        +getDescription() string
        +getCost() double
    }
    class BaseOrder {
        -description: string
        -cost: double
        +getDescription() string
        +getCost() double
    }
    class OrderDecorator {
        #wrappedOrder: unique_ptr~IOrder~
    }
    class ExpressShipping {
        +getDescription() string
        +getCost() double
    }
    class GiftWrap {
        +getDescription() string
        +getCost() double
    }
    class Insurance {
        +getDescription() string
        +getCost() double
    }

    IOrder <|.. BaseOrder
    IOrder <|.. OrderDecorator
    OrderDecorator o--> IOrder
    OrderDecorator <|-- ExpressShipping
    OrderDecorator <|-- GiftWrap
    OrderDecorator <|-- Insurance

    class CheckoutContext {
        -strategy: unique_ptr~IPaymentStrategy~
        +setStrategy(IPaymentStrategy)
        +executePayment(double amount) string
    }
    class IPaymentStrategy {
        <<interface>>
        +pay(double amount) string
    }
    class CreditCardPayment
    class VodafoneCashPayment
    class CashOnDeliveryPayment
    class LegacyBankAdapter {
        -legacyBank: LegacyBankAPI
        +pay(double amount) string
    }
    class LegacyBankAPI {
        +sendWireTransfer(int cents, string currency) string
    }

    CheckoutContext o--> IPaymentStrategy
    IPaymentStrategy <|.. CreditCardPayment
    IPaymentStrategy <|.. VodafoneCashPayment
    IPaymentStrategy <|.. CashOnDeliveryPayment
    IPaymentStrategy <|.. LegacyBankAdapter
    LegacyBankAdapter --> LegacyBankAPI

    class OrderSubject {
        -orderId: string
        -status: string
        -observers: vector~IObserver~
        +attach(IObserver)
        +setStatus(string newStatus) vector~string~
    }
    class IObserver {
        <<interface>>
        +update(string orderId, string status) string
    }
    class CustomerNotifier {
        -customerName: string
        -customerEmail: string
        +update(string orderId, string status) string
    }
    class AdminNotifier {
        +update(string orderId, string status) string
    }

    OrderSubject o--> IObserver
    IObserver <|.. CustomerNotifier
    IObserver <|.. AdminNotifier
```

---

## REST API Reference

| Method | Route | Request Body / Query | Response |
|---|---|---|---|
| `GET` | `/api/products` | — | JSON array of catalog items (`id`, `name`, `price`) |
| `POST` | `/api/register` | `{ name, email, password }` | Registered user summary (`name`, `email`) |
| `POST` | `/api/login` | `{ email, password }` | Authenticated user summary (`name`, `email`) |
| `POST` | `/api/checkout` | `{ customerName, customerEmail, items, addons, paymentMethod }` | Receipt (`orderId`, `description`, `totalCost`, `paymentResult`, `status`, `notifications`) |
| `GET` | `/api/orders` | `?email=<customerEmail>` | Array of orders placed by the specified customer |
| `GET` | `/api/admin/orders` | — | `{ orders: [...], adminLog: [...] }` across all customers |
| `POST` | `/api/order/status` | `{ orderId, status }` | Updated `{ orderId, status, notifications }` triggering customer SMTP + admin log |

---

## Project Structure

```text
.
├── backend/
│   ├── include/
│   │   ├── httplib.h          # Single-header HTTP server
│   │   └── json.hpp           # Single-header JSON library
│   ├── patterns/
│   │   ├── Decorator.h        # Order add-on decorators
│   │   ├── Strategy.h         # Payment strategies & context
│   │   ├── Adapter.h          # Legacy bank gateway adapter
│   │   └── Observer.h         # Order subject, SMTP notifier & admin logger
│   └── main.cpp               # REST API server & in-memory store
├── frontend/
│   ├── index.html             # Customer storefront
│   ├── app.js                 # Storefront client logic
│   ├── admin.html             # Operations admin portal
│   ├── admin.js               # Admin dashboard logic
│   └── style.css              # Shared minimalist stylesheet
├── .dockerignore
├── .env.example               # SMTP configuration template
├── Dockerfile
├── docker-compose.yml
└── SPEC.md
```

---

## Deployment (Docker)

### 1. Configure Environment Variables
Copy `.env.example` to `.env` and supply your SMTP provider credentials (never commit `.env` to version control):

```bash
cp .env.example .env
```

```env
SMTP_HOST=smtp.gmail.com
SMTP_PORT=587
SMTP_USER=your-account@example.com
SMTP_PASS=your-app-password
SMTP_FROM=your-account@example.com
```

### 2. Build and Start
```bash
docker compose up --build -d
```

Once running, access the application at:
- **Customer Storefront:** `http://<host>:8080/`
- **Admin Portal:** `http://<host>:8080/admin.html`

To stop the service:
```bash
docker compose down
```

---

## Third-Party Credits
- [`yhirose/cpp-httplib`](https://github.com/yhirose/cpp-httplib) (MIT License) — Single-header C++ HTTP library
- [`nlohmann/json`](https://github.com/nlohmann/json) (MIT License) — JSON for Modern C++
- [`curl / libcurl`](https://curl.se/libcurl/) (curl License) — SMTP over STARTTLS client transport
