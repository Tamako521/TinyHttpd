#include "tinyhttpd/net/winsock_runtime.h"

#ifdef _WIN32
#include <stdexcept>
#include <winsock2.h>
#endif

namespace tinyhttpd {

WinSockRuntime::WinSockRuntime() {
#ifdef _WIN32
    WSADATA data{};
    const int result = WSAStartup(MAKEWORD(2, 2), &data);
    if (result != 0) {
        throw std::runtime_error("WSAStartup failed");
    }
#endif
}

WinSockRuntime::~WinSockRuntime() {
#ifdef _WIN32
    WSACleanup();
#endif
}

}  // namespace tinyhttpd
