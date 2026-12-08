#include "api.h"

#include <chrono>
#include <iostream>
#include <thread>
#include <vector>

int main() {
    Network_API net(true);
    if (!net.is_valid()) {
        std::cerr << "Host initialization failed\n";
        return 1;
    }

    std::cout << "UDP/TCP test host listening on 127.0.0.1\n";

    // Keep the IDs returned by TCP_connect_with_client().
    // This test is intentionally simple: it does not remove stale IDs
    // after a client disconnects.
    std::vector<short> client_ids;

    while (true) {
        // Accept any pending TCP clients. The accept socket is nonblocking.
        while (true) {
            short id = net.TCP_connect_with_client();
            if (id == INVALID_ID) {
                break;
            }

            client_ids.push_back(id);
            std::cout << "Accepted client with ID " << id << '\n';
        }
        
        //ensure client IDs are valid
        unsigned int i = 0;
        while (i < client_ids.size()) {
            if (net.client_removed(i)) client_ids.erase(client_ids.begin() + i);
            else i++;
        }

        std::vector<short> clients_with_messages;
        net.update(clients_with_messages);

        // UDP registration is handled internally by Network_API::UDP_receive().
        // Once a client has registered, its UDP Ping datagrams are queued here.
        for (short client_id : client_ids) {
            Datagram datagram{};

            while (net.next_UDP_message(datagram, client_id)) {
                std::cout << "UDP packet from client " << client_id
                          << ", type=" << static_cast<int>(datagram.type)
                          << '\n';

                if (datagram.type == static_cast<uint8_t>(UdpType::Ping)) {
                    if (net.send_UDP_PingReturn(client_id)) {
                        std::cout << "Sent UDP PingReturn to client "
                                  << client_id << '\n';
                    } else {
                        std::cerr << "Failed to send UDP PingReturn to client "
                                  << client_id << '\n';
                    }
                }
            }
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(5));

    }

    return 0;
}
