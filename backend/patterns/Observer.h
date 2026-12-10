#pragma once
#include <cstdlib>
#include <cstring>
#include <curl/curl.h>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

// Helper to send a fail-safe SMTP email via libcurl (TLS/STARTTLS)
inline bool sendSmtpEmail(const std::string& toEmail, const std::string& toName,
                          const std::string& subject, const std::string& body) {
    if (toEmail.empty()) return false;
    auto env = [](const char* k, const char* def) { const char* v = std::getenv(k); return v ? std::string(v) : std::string(def); };
    std::string url = "smtp://" + env("SMTP_HOST", "smtp.gmail.com") + ":" + env("SMTP_PORT", "587");
    std::string user = env("SMTP_USER", ""), pass = env("SMTP_PASS", ""), from = env("SMTP_FROM", user.c_str());
    if (from.empty()) from = "orders@novatech.local";

    std::string payload = "From: NovaTech Store <" + from + ">\r\n"
                          "To: " + toName + " <" + toEmail + ">\r\n"
                          "Subject: " + subject + "\r\n\r\n" + body + "\r\n";
    struct UploadState { const std::string* data; size_t pos; } state{&payload, 0};

    CURL* curl = curl_easy_init();
    if (!curl) return false;
    struct curl_slist* rcpts = curl_slist_append(nullptr, ("<" + toEmail + ">").c_str());
    auto readCb = [](char* ptr, size_t size, size_t nmemb, void* userp) -> size_t {
        auto* s = static_cast<UploadState*>(userp);
        size_t avail = s->data->size() - s->pos;
        size_t copyLen = avail < (size * nmemb) ? avail : (size * nmemb);
        if (copyLen > 0) { std::memcpy(ptr, s->data->data() + s->pos, copyLen); s->pos += copyLen; }
        return copyLen;
    };
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_USE_SSL, static_cast<long>(CURLUSESSL_ALL));
    if (!user.empty()) curl_easy_setopt(curl, CURLOPT_USERNAME, user.c_str());
    if (!pass.empty()) curl_easy_setopt(curl, CURLOPT_PASSWORD, pass.c_str());
    curl_easy_setopt(curl, CURLOPT_MAIL_FROM, ("<" + from + ">").c_str());
    curl_easy_setopt(curl, CURLOPT_MAIL_RCPT, rcpts);
    curl_easy_setopt(curl, CURLOPT_READFUNCTION, +readCb);
    curl_easy_setopt(curl, CURLOPT_READDATA, &state);
    curl_easy_setopt(curl, CURLOPT_UPLOAD, 1L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L);

    CURLcode res = curl_easy_perform(curl);
    if (res != CURLE_OK) {
        std::cerr << "[SMTP Error] " << curl_easy_strerror(res) << std::endl;
    }
    curl_slist_free_all(rcpts);
    curl_easy_cleanup(curl);
    return res == CURLE_OK;
}

// [Observer Pattern] Observer Interface
class IObserver {
public:
    virtual ~IObserver() = default;
    virtual std::string update(const std::string& orderId, const std::string& status) const = 0;
};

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

// [Observer Pattern] Concrete Observer (Admin Dashboard Notifier)
class AdminNotifier : public IObserver {
public:
    std::string update(const std::string& orderId, const std::string& status) const override {
        return "[Admin Log] Order " + orderId + " logged with status: " + status;
    }
};

// [Observer Pattern] Subject
class OrderSubject {
private:
    std::string orderId;
    std::string status;
    std::vector<std::shared_ptr<IObserver>> observers;

public:
    explicit OrderSubject(std::string id)
        : orderId(std::move(id)), status("Created") {}

    void attach(std::shared_ptr<IObserver> observer) {
        observers.push_back(std::move(observer));
    }

    std::vector<std::string> setStatus(const std::string& newStatus) {
        status = newStatus;
        std::vector<std::string> notifications;
        for (const auto& obs : observers) {
            notifications.push_back(obs->update(orderId, status));
        }
        return notifications;
    }

    std::string getOrderId() const { return orderId; }
    std::string getStatus() const { return status; }
};
