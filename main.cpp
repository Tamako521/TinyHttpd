#include "tinyhttpd/core/server.h"
#include "tinyhttpd/net/winsock_runtime.h"
#include "tinyhttpd/utils/config.h"
#include "tinyhttpd/utils/logger.h"

#include <exception>
#include <string>

int main(int argc, char* argv[]) {
    const std::string configPath = argc > 1 ? argv[1] : "config/server.conf";

    try {
        tinyhttpd::WinSockRuntime winsock;
        tinyhttpd::Config config = tinyhttpd::Config::loadFromFile(configPath);
        tinyhttpd::Server server(config);
        server.start();
    } catch (const std::exception& ex) {
        tinyhttpd::Logger::instance().error(std::string("server stopped: ") + ex.what());
        return 1;
    }

    return 0;
}
