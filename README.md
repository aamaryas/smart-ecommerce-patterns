# Smart E-Commerce & Checkout Engine

![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?style=flat-square&logo=cplusplus&logoColor=white)
![Docker](https://img.shields.io/badge/Docker-Containerized-2496ED?style=flat-square&logo=docker&logoColor=white)
![REST API](https://img.shields.io/badge/API-REST%20JSON-1E40AF?style=flat-square)
![SMTP/TLS](https://img.shields.io/badge/SMTP-STARTTLS-0F766E?style=flat-square)
![GoF Design Patterns](https://img.shields.io/badge/Architecture-GoF%20Patterns-374151?style=flat-square)

C++17 e-commerce checkout engine and web store built around four Gang of Four (GoF) design patterns with STARTTLS SMTP notifications.  
The server exposes a JSON REST API and serves both the customer storefront (`/`) and the operations console (`/admin.html`) on port `8080`.

---

## System Architecture

- **Backend Runtime:** Single-binary C++17 HTTP server using `cpp-httplib` and `nlohmann/json`, compiled on `ubuntu:24.04` with `libcurl4-openssl-dev` and `ca-certificates`.
- **Transactional Email Delivery:** `CustomerNotifier` sends order confirmation and shipment status emails over STARTTLS (`CURLOPT_USE_SSL = CURLUSESSL_ALL`) via `libcurl`.
- **Web Clients:** Plain HTML5, CSS3, and ES6 JavaScript served directly by the backend:
  - **Customer Storefront (`/`):** Account registration and sign-in, product catalog, delivery and protection add-ons, payment selection, and order status tracking.
  - **Admin Portal (`/admin.html`):** Role-protected operations console with revenue totals, order lifecycle updates (`Placed` -> `Shipped` -> `Delivered`), catalog management (add/remove products), and an activity log feed.

---

## Design Patterns Architecture

| Pattern | Header File | Key Classes | Architectural Role |
|---|---|---|---|
| **Decorator** | `backend/patterns/Decorator.h` | `IOrder`, `BaseOrder`, `OrderDecorator`, `ExpressShipping`, `GiftWrap`, `Insurance` | **Open-Closed Principle:** Stacks optional shipping and protection add-ons at runtime without editing `BaseOrder`. |
| **Strategy** | `backend/patterns/Strategy.h` | `IPaymentStrategy`, `CreditCardPayment`, `VodafoneCashPayment`, `CashOnDeliveryPayment`, `CheckoutContext` | **Low Coupling:** Separates checkout execution from concrete payment algorithms so payment methods swap at runtime. |
| **Adapter** | `backend/patterns/Adapter.h` | `LegacyBankAPI`, `LegacyBankAdapter` | **Interface Compatibility:** Converts decimal currency amounts into integer cents and adapts `sendWireTransfer` to `IPaymentStrategy::pay`. |
| **Observer** | `backend/patterns/Observer.h` | `IObserver`, `CustomerNotifier`, `AdminNotifier`, `OrderSubject` | **High Cohesion:** Decouples order state changes from side effects, notifying SMTP email and admin log subscribers. |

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
| `GET` | `/api/products` | None | JSON array of catalog items (`id`, `name`, `category`, `price`) |
| `POST` | `/api/register` | `{ name, email, password }` | Registered user summary (`name`, `email`, `role`) |
| `POST` | `/api/login` | `{ email, password }` | Authenticated user summary (`name`, `email`, `role`) |
| `POST` | `/api/checkout` | `{ customerName, customerEmail, items, addons, paymentMethod }` | Receipt (`orderId`, `description`, `totalCost`, `paymentResult`, `status`, `notifications`) |
| `GET` | `/api/orders` | `?email=<customerEmail>` | Array of orders placed by the specified customer |
| `GET` | `/api/admin/orders` | None | `{ orders: [...], adminLog: [...] }` across all customers |
| `POST` | `/api/admin/products` | `{ name, category, price }` | Created product (`id`, `name`, `category`, `price`) with HTTP `201` |
| `DELETE` | `/api/admin/products/<id>` | Path parameter `id` | `{ deleted: true, id }` (or HTTP `404` if not found) |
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
│   │   ├── Strategy.h         # Payment strategies and context
│   │   ├── Adapter.h          # Legacy bank gateway adapter
│   │   └── Observer.h         # Order subject, SMTP notifier, and admin logger
│   └── main.cpp               # REST API server and in-memory store
├── docs/
│   ├── Project_Report.md      # Full course project report
│   └── uml-class-diagram.mmd  # Mermaid UML class diagram
├── frontend/
│   ├── index.html             # Customer storefront
│   ├── app.js                 # Storefront client logic
│   ├── admin.html             # Operations console
│   ├── admin.js               # Admin console logic
│   └── style.css              # Shared stylesheet
├── .dockerignore
├── .env.example               # Sample SMTP environment configuration
├── Dockerfile
└── docker-compose.yml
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
- **Operations Console:** `http://<host>:8080/admin.html`

To stop the service:
```bash
docker compose down
```

---

## Team Contributions

| Student Name | Assigned Design Pattern | System Responsibilities |
| :--- | :--- | :--- |
| **Amar Yasser** | **Adapter Pattern** (`Adapter.h`) | Storefront UI (`index.html`, `style.css`), Docker containerization (`Dockerfile`, `docker-compose.yml`), and integration packaging |
| **Abdallah Mohamed** | **Decorator Pattern** (`Decorator.h`) | Dynamic order add-on pricing, cart state management, and storefront checkout logic (`frontend/app.js`, `backend/main.cpp`) |
| **Abdelrahman Ahmed** | **Strategy Pattern** (`Strategy.h`) | Payment context delegation, REST API routing, and role-based authentication (`backend/main.cpp`) |
| **Yassin Salah** | **Observer Pattern** (`Observer.h`) | Order status broadcasting, `libcurl` STARTTLS SMTP notifications, and Admin Console (`frontend/admin.html`, `frontend/admin.js`) |

---

## Third-Party Credits
- [`yhirose/cpp-httplib`](https://github.com/yhirose/cpp-httplib) (MIT License): Single-header C++ HTTP library
- [`nlohmann/json`](https://github.com/nlohmann/json) (MIT License): JSON for Modern C++
- [`curl / libcurl`](https://curl.se/libcurl/) (curl License): SMTP over STARTTLS client transport
