#ifdef _WIN32
#define _WIN32_WINNT 0x0A00
#endif

#include "httplib.h"
#include "json.hpp"
#include "patterns/Adapter.h"
#include "patterns/Decorator.h"
#include "patterns/Observer.h"
#include "patterns/Strategy.h"

#include <algorithm>
#include <cctype>
#include <curl/curl.h>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <vector>

using namespace std;
using json = nlohmann::json;

inline string toLower(string s) {
    transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return tolower(c); });
    return s;
}

inline bool isAdminEmail(const string& email) {
    return toLower(email) == "amxamrxya@gmail.com";
}

struct Product {
    int id;
    string name;
    string category;
    double price;
};

struct User {
    string name;
    string email;
    string password;
    string role;
};

struct OrderRecord {
    string orderId;
    string customerName;
    string customerEmail;
    string description;
    double totalCost;
    string paymentMethod;
    string paymentResult;
    shared_ptr<OrderSubject> subject;
};

int main() {
    curl_global_init(CURL_GLOBAL_DEFAULT);

    vector<Product> catalog = {
        {1, "Mechanical Keyboard", "Peripherals", 1850.0},
        {2, "Wireless Ergonomic Mouse", "Peripherals", 950.0},
        {3, "USB-C Multiport Hub", "Accessories", 650.0},
        {4, "27-Inch IPS Monitor", "Displays", 7200.0},
        {5, "Noise-Canceling Headset", "Audio", 2400.0}
    };

    map<string, User> users;
    users["amxamrxya@gmail.com"] = {"Store Admin", "amxamrxya@gmail.com", "admin123", "admin"};
    map<string, OrderRecord> orders;
    vector<string> adminActivityLog;
    mutex storeMutex;
    int orderCounter = 1000;

    httplib::Server svr;
    string staticDir = filesystem::exists("frontend") ? "frontend" : "../frontend";
    svr.set_mount_point("/", staticDir);

    svr.Post("/api/register", [&](const httplib::Request& req, httplib::Response& res) {
        json body;
        try { body = json::parse(req.body); } catch (...) {
            res.status = 400;
            res.set_content(R"({"error":"Invalid JSON payload"})", "application/json");
            return;
        }
        string name = body.value("name", "");
        string normEmail = toLower(body.value("email", ""));
        string password = body.value("password", "");
        if (name.empty() || normEmail.empty() || password.empty()) {
            res.status = 400;
            res.set_content(R"({"error":"Name, email, and password are required"})", "application/json");
            return;
        }
        string role = isAdminEmail(normEmail) ? "admin" : "customer";
        lock_guard<mutex> lock(storeMutex);
        if (users.count(normEmail) && !isAdminEmail(normEmail)) {
            res.status = 409;
            res.set_content(R"({"error":"An account with this email already exists"})", "application/json");
            return;
        }
        users[normEmail] = {name, normEmail, password, role};
        json resp = {{"name", name}, {"email", normEmail}, {"role", role}};
        res.set_content(resp.dump(), "application/json");
    });

    svr.Post("/api/login", [&](const httplib::Request& req, httplib::Response& res) {
        json body;
        try { body = json::parse(req.body); } catch (...) {
            res.status = 400;
            res.set_content(R"({"error":"Invalid JSON payload"})", "application/json");
            return;
        }
        string normEmail = toLower(body.value("email", ""));
        string password = body.value("password", "");
        lock_guard<mutex> lock(storeMutex);
        auto it = users.find(normEmail);
        if (it == users.end() || it->second.password != password) {
            res.status = 401;
            res.set_content(R"({"error":"Invalid email or password"})", "application/json");
            return;
        }
        json resp = {{"name", it->second.name}, {"email", it->second.email}, {"role", it->second.role}};
        res.set_content(resp.dump(), "application/json");
    });

    svr.Get("/api/products", [&](const httplib::Request&, httplib::Response& res) {
        lock_guard<mutex> lock(storeMutex);
        json list = json::array();
        for (const auto& p : catalog) {
            list.push_back({{"id", p.id}, {"name", p.name}, {"category", p.category}, {"price", p.price}});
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

        string customerName = body.value("customerName", "");
        string customerEmail = body.value("customerEmail", "");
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
        string desc;
        {
            lock_guard<mutex> lock(storeMutex);
            for (const auto& item : body["items"]) {
                int id = item.value("id", 0);
                int qty = item.value("quantity", 1);
                if (qty <= 0) continue;
                for (const auto& p : catalog) {
                    if (p.id == id) {
                        baseCost += p.price * qty;
                        if (!desc.empty()) desc += ", ";
                        desc += p.name + " (x" + to_string(qty) + ")";
                        break;
                    }
                }
            }
        }
        if (desc.empty()) {
            res.status = 400;
            res.set_content(R"({"error":"No valid products selected"})", "application/json");
            return;
        }

        unique_ptr<IOrder> order = make_unique<BaseOrder>(desc, baseCost);
        json addons = body.value("addons", json::object());
        if (addons.value("expressShipping", false)) order = make_unique<ExpressShipping>(move(order));
        if (addons.value("giftWrap", false)) order = make_unique<GiftWrap>(move(order));
        if (addons.value("insurance", false)) order = make_unique<Insurance>(move(order));

        double totalCost = order->getCost();
        string finalDesc = order->getDescription();

        string method = body.value("paymentMethod", "credit_card");
        CheckoutContext checkout;
        if (method == "credit_card") checkout.setStrategy(make_unique<CreditCardPayment>());
        else if (method == "vodafone_cash") checkout.setStrategy(make_unique<VodafoneCashPayment>());
        else if (method == "cod") checkout.setStrategy(make_unique<CashOnDeliveryPayment>());
        else if (method == "legacy_bank") checkout.setStrategy(make_unique<LegacyBankAdapter>());
        else {
            res.status = 400;
            res.set_content(R"({"error":"Unsupported payment method"})", "application/json");
            return;
        }
        string paymentResult = checkout.executePayment(totalCost);

        string orderId;
        shared_ptr<OrderSubject> subject;
        {
            lock_guard<mutex> lock(storeMutex);
            orderId = "ORD-" + to_string(++orderCounter);
            subject = make_shared<OrderSubject>(orderId);
            subject->attach(make_shared<CustomerNotifier>(customerName, customerEmail));
            subject->attach(make_shared<AdminNotifier>());
            orders[orderId] = {orderId, customerName, customerEmail, finalDesc, totalCost, method, paymentResult, subject};
        }

        vector<string> notifications = subject->setStatus("Placed");
        {
            lock_guard<mutex> lock(storeMutex);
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
        string email = req.get_param_value("email");
        lock_guard<mutex> lock(storeMutex);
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
        lock_guard<mutex> lock(storeMutex);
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

    svr.Post("/api/admin/products", [&](const httplib::Request& req, httplib::Response& res) {
        json body;
        try { body = json::parse(req.body); } catch (...) {
            res.status = 400;
            res.set_content(R"({"error":"Invalid JSON payload"})", "application/json");
            return;
        }
        string name = body.value("name", "");
        string category = body.value("category", "General");
        if (category.empty()) category = "General";
        double price = 0.0;
        if (body.contains("price") && body["price"].is_number()) {
            price = body["price"].get<double>();
        }
        if (name.empty() || price <= 0.0) {
            res.status = 400;
            res.set_content(R"({"error":"Product name and a positive price are required"})", "application/json");
            return;
        }

        Product created;
        {
            lock_guard<mutex> lock(storeMutex);
            int nextId = catalog.empty() ? 1 : catalog.back().id + 1;
            created = {nextId, name, category, price};
            catalog.push_back(created);

            ostringstream oss;
            oss << fixed << setprecision(2)
                << "[Admin Log] Added product: " << created.name << " (" << created.price << " EGP)";
            adminActivityLog.push_back(oss.str());
        }

        json response = {
            {"id", created.id},
            {"name", created.name},
            {"category", created.category},
            {"price", created.price}
        };
        res.status = 201;
        res.set_content(response.dump(), "application/json");
    });

    svr.Delete(R"(/api/admin/products/(\d+))", [&](const httplib::Request& req, httplib::Response& res) {
        int targetId = 0;
        try {
            targetId = stoi(req.matches[1]);
        } catch (...) {
            res.status = 400;
            res.set_content(R"({"error":"Invalid product ID"})", "application/json");
            return;
        }

        bool found = false;
        string removedName;
        {
            lock_guard<mutex> lock(storeMutex);
            for (auto it = catalog.begin(); it != catalog.end(); ++it) {
                if (it->id == targetId) {
                    removedName = it->name;
                    catalog.erase(it);
                    adminActivityLog.push_back("[Admin Log] Removed product: " + removedName + " (ID: " + to_string(targetId) + ")");
                    found = true;
                    break;
                }
            }
        }

        if (!found) {
            res.status = 404;
            res.set_content(R"({"error":"Product not found"})", "application/json");
            return;
        }

        json response = {
            {"deleted", true},
            {"id", targetId}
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
        string orderId = body.value("orderId", "");
        string status = body.value("status", "");

        shared_ptr<OrderSubject> subject;
        {
            lock_guard<mutex> lock(storeMutex);
            auto it = orders.find(orderId);
            if (it == orders.end()) {
                res.status = 404;
                res.set_content(R"({"error":"Order not found"})", "application/json");
                return;
            }
            subject = it->second.subject;
        }

        vector<string> notifications = subject->setStatus(status);
        {
            lock_guard<mutex> lock(storeMutex);
            if (notifications.size() > 1) adminActivityLog.push_back(notifications[1]);
        }

        json response = {
            {"orderId", orderId},
            {"status", subject->getStatus()},
            {"notifications", notifications}
        };
        res.set_content(response.dump(), "application/json");
    });

    cout << "NovaTech Store server running at http://localhost:8080\n";
    svr.listen("0.0.0.0", 8080);
    curl_global_cleanup();
    return 0;
}
