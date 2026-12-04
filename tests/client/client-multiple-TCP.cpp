#include "api.h"
#include "protocol.h"
#include "net-common.h"

#include <iostream>
#include <string>
#include <vector>
#include <chrono>

int main(int argc, char* argv[]) {

    std::string hostname = "127.0.0.1";

    if (argc > 1)
        hostname = argv[1];

    Network_API network(false);
    if (!network.is_valid()) {
        std::cerr << "Network not valid. Aborting." << std::endl;
        return 1;
    }

    if (!network.TCP_connect_to_server(hostname)) {
        std::cerr << "Failed to connect to host\n";
        return 1;
    }

    std::cout << "Connected to host!\n";

    while (true) {

        std::cout << "\nPress Enter to send Ping (q to quit): ";

        std::string input;
        std::getline(std::cin, input);

        if (input == "q")
            break;

        // Queue a Ping
        if (!network.send_Ping()) {
            std::cerr << "Failed to queue Ping\n";
            continue;
        }

        std::cout << "Ping queued. Waiting for PingReturn...\n";

        auto start = std::chrono::steady_clock::now();

        bool received = false;

        while (!received) {

            std::vector<int> unused;
            network.update(unused);

            Frame frame;

            while (network.next_TCP_message(frame)) {

                if (frame.type == uint8_t(TcpType::PingReturn)) {

                    auto end = std::chrono::steady_clock::now();

                    auto elapsed =
                        std::chrono::duration_cast<
                            std::chrono::milliseconds
                        >(end - start).count();

                    std::cout << "Received PingReturn!\n";
                    std::cout << "Round-trip time: "
                              << elapsed << " ms\n";

                    received = true;
                    break;
                }
            }
        }
    }

    network.close();
    return 0;
}