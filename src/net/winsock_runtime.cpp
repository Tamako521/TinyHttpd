#include "tinyhttpd/net/winsock_runtime.h"

#include <stdexcept>
#include <winsock2.h>

namespace tinyhttpd {

WinSockRuntime::WinSockRuntime() {
    WSADATA data{};
    const int result = WSAStartup(MAKEWORD(2, 2), &data);
    if (result != 0) {
        throw std::runtime_error("WSAStartup failed");
    }
}

WinSockRuntime::~WinSockRuntime() {
    WSACleanup();
}

}  // namespace tinyhttpd
