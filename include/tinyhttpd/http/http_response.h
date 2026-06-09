#pragma once

#include <map>
#include <string>

namespace tinyhttpd {

class HttpResponse {
public:
    HttpResponse(int statusCode, std::string reason);

    static HttpResponse text(int statusCode, const std::string& reason, const std::string& body);
    static HttpResponse json(int statusCode, const std::string& reason, const std::string& body);
    static HttpResponse html(int statusCode, const std::string& reason, const std::string& body);

    void setHeader(const std::string& name, const std::string& value);
    void setBody(std::string body);
    void setContentType(const std::string& contentType);

    int statusCode() const;
    std::string toString(bool includeBody = true) const;

private:
    int statusCode_;
    std::string reason_;
    std::map<std::string, std::string> headers_;
    std::string body_;
};

}  // namespace tinyhttpd
