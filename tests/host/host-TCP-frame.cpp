
#include "api.h"

#include <iostream>

int main() {
    Network_API network(true);

    // Wait for client connection
    if (!network.TCP_connect_with_client()) {
        std::cerr << "Client connection failed\n";
        return 1;
    }

    std::cout << "\nWaiting for 3 pings...\n";

    int ping_count = 0;

    while (ping_count < 3) {

        // Receive raw TCP bytes and append to FrameAccumulator
        if (!network.receive_TCP_stream()) {
            std::cerr << "TCP receive failed\n";
            return 1;
        }

        Frame frame;

        // Extract every complete frame currently available
        while (network.next_TCP_message(frame)) {

            if (frame.type == uint8_t(TcpType::Ping)) {
                ping_count++;

                std::cout << "Received Ping "
                          << ping_count << "/3\n";
            }
            else {
                std::cout << "Received unexpected message type: "
                          << unsigned(frame.type) << "\n";
            }

            if (ping_count >= 3)
                break;
        }
    }

    std::cout << "\nSuccessfully received all 3 pings!\n";

    network.close();

    return 0;
}
