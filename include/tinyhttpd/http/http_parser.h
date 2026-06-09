#pragma once

#include "tinyhttpd/http/http_request.h"

#include <optional>
#include <string>

namespace tinyhttpd {

std::optional<HttpRequest> parseHttpRequest(const std::string& rawRequest);

}  // namespace tinyhttpd
