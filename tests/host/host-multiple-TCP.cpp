#include "api.h"
#include "protocol.h"

#include <iostream>
#include <vector>

int main() {
    Network_API network(true);
    if (!network.is_valid()) {
        std::cerr << "Network not valid. Aborting" << std::endl;
        return 1;
    }

    std::cout << "Host running. Waiting for clients...\n";

    while (true) {
        // Attempt to accept a new client.
        // Returns INVALID_ID if no connection is waiting.
        short new_client = network.TCP_connect_with_client();

        // Service all currently connected clients.
        std::vector<int> clients_with_messages;
        network.update(clients_with_messages);

        // Process messages from each client.
        for (int client_id : clients_with_messages) {
            Frame frame;

            // Extract every complete message from this client.
            while (network.next_TCP_message(frame, client_id)) {

                std::cout << "Received message from client "
                          << client_id << "\n";

                switch (frame.type) {
                    case int(TcpType::Ping):
                        std::cout << "Received Ping\n";

                        network.send_PingReturn(client_id);
                        break;

                    default:
                        std::cout << "Received unknown message type\n";
                        break;
                }
            }
        }
    }

    return 0;
}