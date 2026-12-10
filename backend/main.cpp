#ifdef _WIN32
#define _WIN32_WINNT 0x0A00
#endif

#include "httplib.h"
#include "json.hpp"
#include "patterns/Adapter.h"
#include "patterns/Decorator.h"
#include "patterns/Observer.h"
#include "patterns/Strategy.h"

#include <curl/curl.h>
#include <filesystem>
#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

using json = nlohmann::json;

struct Product {
    int id;
    std::string name;
    double price;
};

struct User {
    std::string name;
    std::string email;
    std::string password;
};

struct OrderRecord {
    std::string orderId;
    std::string customerName;
    std::string customerEmail;
    std::string description;
    double totalCost;
    std::string paymentMethod;
    std::string paymentResult;
    std::shared_ptr<OrderSubject> subject;
};

int main() {
    curl_global_init(CURL_GLOBAL_DEFAULT);

    std::vector<Product> catalog = {
        {1, "Mechanical Keyboard", 1850.0},
        {2, "Wireless Ergonomic Mouse", 950.0},
        {3, "USB-C Multiport Hub", 650.0},
        {4, "27-Inch IPS Monitor", 7200.0},
        {5, "Noise-Canceling Headset", 2400.0}
    };

    std::map<std::string, User> users;
    std::map<std::string, OrderRecord> orders;
    std::vector<std::string> adminActivityLog;
    std::mutex storeMutex;
    int orderCounter = 1000;

    httplib::Server svr;
    std::string staticDir = std::filesystem::exists("frontend") ? "frontend" : "../frontend";
    svr.set_mount_point("/", staticDir);

    svr.Post("/api/register", [&](const httplib::Request& req, httplib::Response& res) {
        json body;
        try { body = json::parse(req.body); } catch (...) {
            res.status = 400;
            res.set_content(R"({"error":"Invalid JSON payload"})", "application/json");
            return;
        }
        std::string name = body.value("name", "");
        std::string email = body.value("email", "");
        std::string password = body.value("password", "");
        if (name.empty() || email.empty() || password.empty()) {
            res.status = 400;
            res.set_content(R"({"error":"Name, email, and password are required"})", "application/json");
            return;
        }
        std::lock_guard<std::mutex> lock(storeMutex);
        if (users.count(email)) {
            res.status = 409;
            res.set_content(R"({"error":"An account with this email already exists"})", "application/json");
            return;
        }
        users[email] = {name, email, password};
        json resp = {{"name", name}, {"email", email}};
        res.set_content(resp.dump(), "application/json");
    });

    svr.Post("/api/login", [&](const httplib::Request& req, httplib::Response& res) {
        json body;
        try { body = json::parse(req.body); } catch (...) {
            res.status = 400;
            res.set_content(R"({"error":"Invalid JSON payload"})", "application/json");
            return;
        }
        std::string email = body.value("email", "");
        std::string password = body.value("password", "");
        std::lock_guard<std::mutex> lock(storeMutex);
        auto it = users.find(email);
        if (it == users.end() || it->second.password != password) {
            res.status = 401;
            res.set_content(R"({"error":"Invalid email or password"})", "application/json");
            return;
        }
        json resp = {{"name", it->second.name}, {"email", it->second.email}};
        res.set_content(resp.dump(), "application/json");
    });

    svr.Get("/api/products", [&catalog](const httplib::Request&, httplib::Response& res) {
        json list = json::array();
        for (const auto& p : catalog) {
            list.push_back({{"id", p.id}, {"name", p.name}, {"price", p.price}});
        }
        res.set_content(list.dump(), "application/json");
    });

    svr.Post("/api/checkout", [&](const httplib::Request& req, httplib::Response& res) {
        json body;
        try { body = json::parse(req.body); } catch (...) {
            res.status = 400;
            res.set_content(R"({"error":"Invalid JSON payload"})", "application/json");
            return;
        }

        std::string customerName = body.value("customerName", "");
        std::string customerEmail = body.value("customerEmail", "");
        if (customerName.empty() || customerEmail.empty()) {
            res.status = 400;
            res.set_content(R"({"error":"Please sign in or register before placing an order"})", "application/json");
            return;
        }

        if (!body.contains("items") || !body["items"].is_array() || body["items"].empty()) {
            res.status = 400;
            res.set_content(R"({"error":"Cart cannot be empty"})", "application/json");
            return;
        }

        double baseCost = 0.0;
        std::string desc;
        for (const auto& item : body["items"]) {
            int id = item.value("id", 0);
            int qty = item.value("quantity", 1);
            if (qty <= 0) continue;
            for (const auto& p : catalog) {
                if (p.id == id) {
                    baseCost += p.price * qty;
                    if (!desc.empty()) desc += ", ";
                    desc += p.name + " (x" + std::to_string(qty) + ")";
                    break;
                }
            }
        }
        if (desc.empty()) {
            res.status = 400;
            res.set_content(R"({"error":"No valid products selected"})", "application/json");
            return;
        }

        std::unique_ptr<IOrder> order = std::make_unique<BaseOrder>(desc, baseCost);
        json addons = body.value("addons", json::object());
        if (addons.value("expressShipping", false)) order = std::make_unique<ExpressShipping>(std::move(order));
        if (addons.value("giftWrap", false)) order = std::make_unique<GiftWrap>(std::move(order));
        if (addons.value("insurance", false)) order = std::make_unique<Insurance>(std::move(order));

        double totalCost = order->getCost();
        std::string finalDesc = order->getDescription();

        std::string method = body.value("paymentMethod", "credit_card");
        CheckoutContext checkout;
        if (method == "credit_card") checkout.setStrategy(std::make_unique<CreditCardPayment>());
        else if (method == "vodafone_cash") checkout.setStrategy(std::make_unique<VodafoneCashPayment>());
        else if (method == "cod") checkout.setStrategy(std::make_unique<CashOnDeliveryPayment>());
        else if (method == "legacy_bank") checkout.setStrategy(std::make_unique<LegacyBankAdapter>());
        else {
            res.status = 400;
            res.set_content(R"({"error":"Unsupported payment method"})", "application/json");
            return;
        }
        std::string paymentResult = checkout.executePayment(totalCost);

        std::string orderId;
        std::shared_ptr<OrderSubject> subject;
        {
            std::lock_guard<std::mutex> lock(storeMutex);
            orderId = "ORD-" + std::to_string(++orderCounter);
            subject = std::make_shared<OrderSubject>(orderId);
            subject->attach(std::make_shared<CustomerNotifier>(customerName, customerEmail));
            subject->attach(std::make_shared<AdminNotifier>());
            orders[orderId] = {orderId, customerName, customerEmail, finalDesc, totalCost, method, paymentResult, subject};
        }

        std::vector<std::string> notifications = subject->setStatus("Placed");
        {
            std::lock_guard<std::mutex> lock(storeMutex);
            if (notifications.size() > 1) adminActivityLog.push_back(notifications[1]);
        }

        json response = {
            {"orderId", orderId},
            {"customerName", customerName},
            {"customerEmail", customerEmail},
            {"description", finalDesc},
            {"totalCost", totalCost},
            {"paymentMethod", method},
            {"paymentResult", paymentResult},
            {"status", subject->getStatus()},
            {"notifications", notifications}
        };
        res.set_content(response.dump(), "application/json");
    });

    svr.Get("/api/orders", [&](const httplib::Request& req, httplib::Response& res) {
        std::string email = req.get_param_value("email");
        std::lock_guard<std::mutex> lock(storeMutex);
        json list = json::array();
        for (const auto& [id, rec] : orders) {
            if (!email.empty() && rec.customerEmail != email) continue;
            list.push_back({
                {"orderId", rec.orderId},
                {"customerName", rec.customerName},
                {"customerEmail", rec.customerEmail},
                {"description", rec.description},
                {"totalCost", rec.totalCost},
                {"paymentMethod", rec.paymentMethod},
                {"paymentResult", rec.paymentResult},
                {"status", rec.subject->getStatus()}
            });
        }
        res.set_content(list.dump(), "application/json");
    });

    svr.Get("/api/admin/orders", [&](const httplib::Request&, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(storeMutex);
        json list = json::array();
        for (const auto& [id, rec] : orders) {
            list.push_back({
                {"orderId", rec.orderId},
                {"customerName", rec.customerName},
                {"customerEmail", rec.customerEmail},
                {"description", rec.description},
                {"totalCost", rec.totalCost},
                {"paymentMethod", rec.paymentMethod},
                {"paymentResult", rec.paymentResult},
                {"status", rec.subject->getStatus()}
            });
        }
        json response = {
            {"orders", list},
            {"adminLog", adminActivityLog}
        };
        res.set_content(response.dump(), "application/json");
    });

    svr.Post("/api/order/status", [&](const httplib::Request& req, httplib::Response& res) {
        json body;
        try { body = json::parse(req.body); } catch (...) {
            res.status = 400;
            res.set_content(R"({"error":"Invalid JSON payload"})", "application/json");
            return;
        }
        std::string orderId = body.value("orderId", "");
        std::string status = body.value("status", "");

        std::shared_ptr<OrderSubject> subject;
        {
            std::lock_guard<std::mutex> lock(storeMutex);
            auto it = orders.find(orderId);
            if (it == orders.end()) {
                res.status = 404;
                res.set_content(R"({"error":"Order not found"})", "application/json");
                return;
            }
            subject = it->second.subject;
        }

        std::vector<std::string> notifications = subject->setStatus(status);
        {
            std::lock_guard<std::mutex> lock(storeMutex);
            if (notifications.size() > 1) adminActivityLog.push_back(notifications[1]);
        }

        json response = {
            {"orderId", orderId},
            {"status", subject->getStatus()},
            {"notifications", notifications}
        };
        res.set_content(response.dump(), "application/json");
    });

    std::cout << "NovaTech Store server running at http://localhost:8080\n";
    svr.listen("0.0.0.0", 8080);
    curl_global_cleanup();
    return 0;
}
