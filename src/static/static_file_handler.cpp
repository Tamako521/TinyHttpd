#include "tinyhttpd/static/static_file_handler.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <unordered_map>
#include <utility>

namespace tinyhttpd {
namespace {

std::string stripQuery(std::string path) {
    const auto pos = path.find('?');
    if (pos != std::string::npos) {
        path.erase(pos);
    }
    return path;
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

std::string lowerPath(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return value;
}

std::string jsonEscape(const std::string& value) {
    std::string output;
    output.reserve(value.size());
    for (char ch : value) {
        if (ch == '"' || ch == '\\') {
            output.push_back('\\');
            output.push_back(ch);
        } else if (ch == '\n') {
            output += "\\n";
        } else if (ch == '\r') {
            output += "\\r";
        } else {
            output.push_back(ch);
        }
    }
    return output;
}

std::filesystem::path safeWeaklyCanonical(const std::filesystem::path& path) {
    std::error_code ec;
    auto normalized = std::filesystem::weakly_canonical(path, ec);
    if (ec) {
        normalized = std::filesystem::absolute(path, ec).lexically_normal();
    }
    return normalized;
}

}  // namespace

StaticFileHandler::StaticFileHandler(std::string documentRoot)
    : root_(safeWeaklyCanonical(std::filesystem::path(std::move(documentRoot)))) {}

HttpResponse StaticFileHandler::serve(const HttpRequest& request) const {
    const auto filePath = resolvePath(request.path);
    if (!isInsideRoot(filePath)) {
        return HttpResponse::text(403, "Forbidden", "403 Forbidden\n");
    }

    std::error_code ec;
    if (!std::filesystem::exists(filePath, ec) || !std::filesystem::is_regular_file(filePath, ec)) {
        return HttpResponse::text(404, "Not Found", "404 Not Found\n");
    }

    try {
        HttpResponse response(200, "OK");
        response.setContentType(mimeType(filePath));
        response.setBody(readFile(filePath));
        return response;
    } catch (const std::exception&) {
        return HttpResponse::text(500, "Internal Server Error", "500 Internal Server Error\n");
    }
}

std::string StaticFileHandler::listFilesJson() const {
    std::ostringstream body;
    body << "{\"root\":\"" << jsonEscape(root_.string()) << "\",\"files\":[";

    std::error_code ec;
    bool first = true;
    for (const auto& entry : std::filesystem::directory_iterator(root_, ec)) {
        if (ec) {
            break;
        }

        if (!first) {
            body << ",";
        }

        const bool isDirectory = entry.is_directory(ec);
        const bool isFile = entry.is_regular_file(ec);
        const auto size = isFile ? entry.file_size(ec) : 0;

        body << "{"
             << "\"name\":\"" << jsonEscape(entry.path().filename().string()) << "\","
             << "\"kind\":\"" << (isDirectory ? "directory" : "file") << "\","
             << "\"size\":" << size << ","
             << "\"mime\":\"" << jsonEscape(isFile ? mimeType(entry.path()) : "inode/directory") << "\""
             << "}";
        first = false;
    }

    body << "]}";
    return body.str();
}

std::string StaticFileHandler::fileInfoJson(const std::string& requestPath) const {
    const auto filePath = resolvePath(requestPath.empty() ? "/" : requestPath);
    const bool safe = isInsideRoot(filePath);

    std::error_code ec;
    const bool exists = safe && std::filesystem::exists(filePath, ec);
    const bool regularFile = exists && std::filesystem::is_regular_file(filePath, ec);
    const bool directory = exists && std::filesystem::is_directory(filePath, ec);
    const auto size = regularFile ? std::filesystem::file_size(filePath, ec) : 0;

    std::ostringstream body;
    body << "{"
         << "\"request_path\":\"" << jsonEscape(requestPath) << "\","
         << "\"resolved_path\":\"" << jsonEscape(filePath.string()) << "\","
         << "\"inside_root\":" << (safe ? "true" : "false") << ","
         << "\"exists\":" << (exists ? "true" : "false") << ","
         << "\"regular_file\":" << (regularFile ? "true" : "false") << ","
         << "\"directory\":" << (directory ? "true" : "false") << ","
         << "\"size\":" << size << ","
         << "\"mime\":\"" << jsonEscape(regularFile ? mimeType(filePath) : "") << "\""
         << "}";
    return body.str();
}

std::filesystem::path StaticFileHandler::resolvePath(const std::string& requestPath) const {
    std::string path = urlDecode(stripQuery(requestPath));
    if (path.empty() || path == "/") {
        path = "/index.html";
    }

    while (!path.empty() && (path.front() == '/' || path.front() == '\\')) {
        path.erase(path.begin());
    }
    std::replace(path.begin(), path.end(), '\\', '/');

    return safeWeaklyCanonical(root_ / path);
}

bool StaticFileHandler::isInsideRoot(const std::filesystem::path& path) const {
    const auto rootText = lowerPath(root_.wstring().empty() ? root_.string() : root_.string());
    const auto pathText = lowerPath(path.wstring().empty() ? path.string() : path.string());

    if (pathText == rootText) {
        return true;
    }
    if (pathText.size() <= rootText.size()) {
        return false;
    }

    const char next = pathText[rootText.size()];
    return pathText.rfind(rootText, 0) == 0 && (next == '/' || next == '\\');
}

std::string StaticFileHandler::readFile(const std::filesystem::path& path) const {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        throw std::runtime_error("failed to open static file");
    }

    std::ostringstream content;
    content << file.rdbuf();
    return content.str();
}

std::string StaticFileHandler::mimeType(const std::filesystem::path& path) const {
    static const std::unordered_map<std::string, std::string> types = {
        {".html", "text/html; charset=utf-8"},
        {".htm", "text/html; charset=utf-8"},
        {".css", "text/css; charset=utf-8"},
        {".js", "application/javascript; charset=utf-8"},
        {".json", "application/json; charset=utf-8"},
        {".txt", "text/plain; charset=utf-8"},
        {".png", "image/png"},
        {".jpg", "image/jpeg"},
        {".jpeg", "image/jpeg"},
        {".gif", "image/gif"},
        {".svg", "image/svg+xml"},
        {".ico", "image/x-icon"},
    };

    const auto ext = lowerPath(path.extension().string());
    const auto it = types.find(ext);
    return it == types.end() ? "application/octet-stream" : it->second;
}

}  // namespace tinyhttpd
