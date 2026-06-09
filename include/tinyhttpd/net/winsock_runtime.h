#pragma once

namespace tinyhttpd {

class WinSockRuntime {
public:
    WinSockRuntime();
    ~WinSockRuntime();

    WinSockRuntime(const WinSockRuntime&) = delete;
    WinSockRuntime& operator=(const WinSockRuntime&) = delete;
};

} 