#include "tinyhttpd/http/http_response.h"

#include <sstream>
#include <utility>

namespace tinyhttpd {

HttpResponse::HttpResponse(int statusCode, std::string reason)
    : statusCode_(statusCode), reason_(std::move(reason)) {
    headers_["Server"] = "TinyHttpd";
    headers_["Connection"] = "close";
}

HttpResponse HttpResponse::text(int statusCode, const std::string& reason, const std::string& body) {
    HttpResponse response(statusCode, reason);
    response.setContentType("text/plain; charset=utf-8");
    response.setBody(body);
    return response;
}

HttpResponse HttpResponse::json(int statusCode, const std::string& reason, const std::string& body) {
    HttpResponse response(statusCode, reason);
    response.setContentType("application/json; charset=utf-8");
    response.setBody(body);
    return response;
}

HttpResponse HttpResponse::html(int statusCode, const std::string& reason, const std::string& body) {
    HttpResponse response(statusCode, reason);
    response.setContentType("text/html; charset=utf-8");
    response.setBody(body);
    return response;
}

void HttpResponse::setHeader(const std::string& name, const std::string& value) {
    headers_[name] = value;
}

void HttpResponse::setBody(std::string body) {
    body_ = std::move(body);
    headers_["Content-Length"] = std::to_string(body_.size());
}

void HttpResponse::setContentType(const std::string& contentType) {
    headers_["Content-Type"] = contentType;
}

int HttpResponse::statusCode() const {
    return statusCode_;
}

std::string HttpResponse::toString(bool includeBody) const {
    std::ostringstream oss;
    oss << "HTTP/1.1 " << statusCode_ << ' ' << reason_ << "\r\n";
    for (const auto& [name, value] : headers_) {
        oss << name << ": " << value << "\r\n";
    }
    oss << "\r\n";
    if (includeBody) {
        oss << body_;
    }
    return oss.str();
}

}  // namespace tinyhttpd
