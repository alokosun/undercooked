
#include "api.h"

#include <iostream>

int main(int argc, char* argv[]) {

    Network_API network(false);

    // Default to localhost, or accept a hostname/IP argument
    std::string hostname =
        argc > 1 ? argv[1] : "127.0.0.1";

    if (!network.TCP_connect_to_server(hostname)) {
        std::cerr << "Connection failed\n";
        return 1;
    }

    std::cout << "\nSending 3 pings...\n";

    for (int i = 0; i < 3; i++) {

        if (!network.send_Ping()) {
            std::cerr << "Ping " << i + 1 << " failed\n";
            network.close();
            return 1;
        }

        std::cout << "Sent Ping "
                  << i + 1 << "/3\n";
    }

    std::cout << "\nSuccessfully sent all 3 pings!\n";

    network.close();

    return 0;
}
