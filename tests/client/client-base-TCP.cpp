#include <iostream>

#include "net-platform.h"

int main(int argc, char* argv[]) {
    if (!platform_init()) {
        std::cerr << "Initialization failed\n";
        return 1;
    }

    // Default to localhost, or accept an IP/hostname argument.
    std::string hostname =
        argc > 1 ? argv[1] : "127.0.0.1";

    Address server;

    if (!resolve(hostname, TCP_PORT, server)) {
        std::cerr << "Resolve failed\n";
        platform_shutdown();
        return 1;
    }

    std::cout << "Resolved: " << server.to_string() << "\n";

    Socket client = tcp_create();

    if (!valid_socket(client)) {
        std::cerr << "TCP creation failed\n";
        platform_shutdown();
        return 1;
    }

    IoResult connection = connect_to(client, server);

    if (connection.result != Result::Ok) {
        std::cerr << "Connect failed: "
                  << connection.os_error << "\n";

        close_socket(client);
        platform_shutdown();
        return 1;
    }

    std::cout << "Connected to host\n";

    // Send message
    const char message[] = "Hello from client!\n";

    IoResult sent = tcp_send(
        client, message, sizeof(message) - 1
    );

    if (sent.result != Result::Ok) {
        std::cerr << "Send failed\n";
        close_socket(client);
        platform_shutdown();
        return 1;
    }

    std::cout << "Message sent\n";

    // Receive response
    char buffer[1024];

    IoResult received = tcp_recv(
        client, buffer, sizeof(buffer) - 1
    );

    if (received.result == Result::Ok && received.bytes > 0) {
        buffer[received.bytes] = '\0';
        std::cout << "Host replied: " << buffer;
    }
    else {
        std::cerr << "Receive failed\n";
    }

    close_socket(client);
    platform_shutdown();

    return 0;
}