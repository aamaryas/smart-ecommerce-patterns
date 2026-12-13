#pragma once
#include <cstdlib>
#include <cstring>
#include <curl/curl.h>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

using namespace std;

// Send SMTP email over STARTTLS using libcurl
inline bool sendSmtpEmail(const string& toEmail, const string& toName,
                          const string& subject, const string& body) {
    if (toEmail.empty()) return false;
    auto env = [](const char* k, const char* def) { const char* v = getenv(k); return v ? string(v) : string(def); };
    string url = "smtp://" + env("SMTP_HOST", "smtp.gmail.com") + ":" + env("SMTP_PORT", "587");
    string user = env("SMTP_USER", ""), pass = env("SMTP_PASS", ""), from = env("SMTP_FROM", user.c_str());
    if (from.empty()) from = "orders@novatech.local";

    string payload = "From: NovaTech Store <" + from + ">\r\n"
                     "To: " + toName + " <" + toEmail + ">\r\n"
                     "Subject: " + subject + "\r\n\r\n" + body + "\r\n";
    struct UploadState { const string* data; size_t pos; } state{&payload, 0};

    CURL* curl = curl_easy_init();
    if (!curl) return false;
    struct curl_slist* rcpts = curl_slist_append(nullptr, ("<" + toEmail + ">").c_str());
    auto readCb = [](char* ptr, size_t size, size_t nmemb, void* userp) -> size_t {
        auto* s = static_cast<UploadState*>(userp);
        size_t avail = s->data->size() - s->pos;
        size_t copyLen = avail < (size * nmemb) ? avail : (size * nmemb);
        if (copyLen > 0) { memcpy(ptr, s->data->data() + s->pos, copyLen); s->pos += copyLen; }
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
        cerr << "[SMTP Error] " << curl_easy_strerror(res) << endl;
    }
    curl_slist_free_all(rcpts);
    curl_easy_cleanup(curl);
    return res == CURLE_OK;
}

// [Observer Pattern] Observer Interface
class IObserver {
public:
    virtual ~IObserver() = default;
    virtual string update(const string& orderId, const string& status) const = 0;
};

// [Observer Pattern] Concrete Observer (Customer Email Notifier)
class CustomerNotifier : public IObserver {
private:
    string customerName;
    string customerEmail;

public:
    CustomerNotifier(string name, string email)
        : customerName(move(name)), customerEmail(move(email)) {}

    string update(const string& orderId, const string& status) const override {
        string subject = "NovaTech Order " + orderId + " - " + status;
        string body = "Hello " + customerName + ",\n\nYour order " + orderId +
                      " status is now: " + status + ".\n\nThank you for shopping at NovaTech Store.";
        bool sent = sendSmtpEmail(customerEmail, customerName, subject, body);
        return string(sent ? "[Email Sent to " : "[Email Failed for ") +
               customerEmail + "] Order " + orderId + " status: " + status;
    }
};

// [Observer Pattern] Concrete Observer (Admin Dashboard Notifier)
class AdminNotifier : public IObserver {
public:
    string update(const string& orderId, const string& status) const override {
        return "[Admin Log] Order " + orderId + " logged with status: " + status;
    }
};

// [Observer Pattern] Subject
class OrderSubject {
private:
    string orderId;
    string status;
    vector<shared_ptr<IObserver>> observers;

public:
    explicit OrderSubject(string id)
        : orderId(move(id)), status("Created") {}

    void attach(shared_ptr<IObserver> observer) {
        observers.push_back(move(observer));
    }

    vector<string> setStatus(const string& newStatus) {
        status = newStatus;
        vector<string> notifications;
        for (const auto& obs : observers) {
            notifications.push_back(obs->update(orderId, status));
        }
        return notifications;
    }

    string getOrderId() const { return orderId; }
    string getStatus() const { return status; }
};
