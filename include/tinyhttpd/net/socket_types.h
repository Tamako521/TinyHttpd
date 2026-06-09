#pragma once

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>

namespace tinyhttpd {
using SocketHandle = SOCKET;
using SocketLength = int;
constexpr SocketHandle invalidSocket = INVALID_SOCKET;
constexpr int socketError = SOCKET_ERROR;
}  // namespace tinyhttpd

#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

namespace tinyhttpd {
using SocketHandle = int;
using SocketLength = socklen_t;
constexpr SocketHandle invalidSocket = -1;
constexpr int socketError = -1;
}  // namespace tinyhttpd

#endif
