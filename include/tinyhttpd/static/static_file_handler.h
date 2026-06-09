#pragma once

#include "tinyhttpd/http/http_request.h"
#include "tinyhttpd/http/http_response.h"

#include <filesystem>
#include <string>

namespace tinyhttpd {

class StaticFileHandler {
public:
    explicit StaticFileHandler(std::string documentRoot);

    HttpResponse serve(const HttpRequest& request) const;
    std::string listFilesJson() const;
    std::string fileInfoJson(const std::string& requestPath) const;

private:
    std::filesystem::path resolvePath(const std::string& requestPath) const;
    bool isInsideRoot(const std::filesystem::path& path) const;
    std::string readFile(const std::filesystem::path& path) const;
    std::string mimeType(const std::filesystem::path& path) const;

    std::filesystem::path root_;
};

}  // namespace tinyhttpd
