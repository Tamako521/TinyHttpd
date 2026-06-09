#include "tinyhttpd/http/http_parser.h"

#include <algorithm>
#include <cctype>
#include <sstream>

namespace tinyhttpd {
namespace {

std::string trim(const std::string& text) {
    auto begin = text.begin();
    while (begin != text.end() && std::isspace(static_cast<unsigned char>(*begin))) {
        ++begin;
    }

    auto end = text.end();
    while (end != begin && std::isspace(static_cast<unsigned char>(*(end - 1)))) {
        --end;
    }

    return std::string(begin, end);
}

std::string toLower(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return text;
}

int hexValue(char ch) {
    if (ch >= '0' && ch <= '9') {
        return ch - '0';
    }
    if (ch >= 'a' && ch <= 'f') {
        return ch - 'a' + 10;
    }
    if (ch >= 'A' && ch <= 'F') {
        return ch - 'A' + 10;
    }
    return -1;
}

std::string urlDecode(const std::string& text) {
    std::string output;
    output.reserve(text.size());

    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '%' && i + 2 < text.size()) {
            const int high = hexValue(text[i + 1]);
            const int low = hexValue(text[i + 2]);
            if (high >= 0 && low >= 0) {
                output.push_back(static_cast<char>(high * 16 + low));
                i += 2;
                continue;
            }
        }
        output.push_back(text[i] == '+' ? ' ' : text[i]);
    }

    return output;
}

void parseTarget(HttpRequest& request, const std::string& target) {
    request.target = target;

    const auto queryPos = target.find('?');
    if (queryPos == std::string::npos) {
        request.path = target;
        return;
    }

    request.path = target.substr(0, queryPos);
    request.queryString = target.substr(queryPos + 1);

    std::istringstream pairs(request.queryString);
    std::string pair;
    while (std::getline(pairs, pair, '&')) {
        if (pair.empty()) {
            continue;
        }

        const auto equalPos = pair.find('=');
        const std::string key = urlDecode(pair.substr(0, equalPos));
        const std::string value = equalPos == std::string::npos
            ? ""
            : urlDecode(pair.substr(equalPos + 1));
        if (!key.empty()) {
            request.queryParams[key] = value;
        }
    }
}

}  // namespace

std::optional<HttpRequest> parseHttpRequest(const std::string& rawRequest) {
    std::istringstream stream(rawRequest);
    std::string line;

    if (!std::getline(stream, line)) {
        return std::nullopt;
    }
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }

    std::istringstream requestLine(line);
    HttpRequest request;
    std::string target;
    if (!(requestLine >> request.method >> target >> request.version)) {
        return std::nullopt;
    }

    parseTarget(request, target);

    if (request.method.empty() || request.path.empty() || request.version.rfind("HTTP/", 0) != 0) {
        return std::nullopt;
    }

    while (std::getline(stream, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty()) {
            break;
        }

        const auto colonPos = line.find(':');
        if (colonPos == std::string::npos) {
            continue;
        }

        const std::string name = toLower(trim(line.substr(0, colonPos)));
        const std::string value = trim(line.substr(colonPos + 1));
        if (!name.empty()) {
            request.headers[name] = value;
        }
    }

    return request;
}

}  // namespace tinyhttpd
