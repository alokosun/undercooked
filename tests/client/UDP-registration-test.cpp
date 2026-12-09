#include "api.h"

#include <chrono>
#include <iostream>
#include <thread>
#include <vector>

int main() {
    Network_API net(false);
    if (!net.is_valid()) {
        std::cerr << "Client initialization failed\n";
        return 1;
    }

    if (!net.TCP_connect_to_server("127.0.0.1")) {
        std::cerr << "Could not connect to host\n";
        return 1;
    }

    std::cout << "Connected to host over TCP.\n";
    std::cout << "UDP registration is sent/retried internally by update().\n";

    using clock = std::chrono::steady_clock;
    auto next_ping = clock::now() + std::chrono::seconds(2);

    while (true) {
        std::vector<short> clients_with_messages;
        net.update(clients_with_messages);

        // Registration_ACK is consumed internally by UDP_receive().
        // Therefore it should not appear in this application-level queue.
        Datagram datagram{};
        while (net.next_UDP_message(datagram, INVALID_ID)) {
            std::cout << "Received UDP packet from host, type="
                      << static_cast<int>(datagram.type) << '\n';

            if (datagram.type == static_cast<uint8_t>(UdpType::PingReturn)) {
                std::cout << "UDP ping round-trip succeeded.\n";
            }
        }

        // Wait briefly before the first ping so the host has time to receive
        // the registration and the client has time to process its ACK.
        // If the ACK is lost, update() continues retrying registration.
        auto now = clock::now();
        if (now >= next_ping) {
            if (net.send_UDP_Ping(INVALID_ID)) {
                std::cout << "Sent UDP Ping\n";
            } else {
                std::cerr << "UDP Ping send failed\n";
            }

            next_ping = now + std::chrono::seconds(1);
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }

    return 0;
}
