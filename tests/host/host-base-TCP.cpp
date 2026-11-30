#include <iostream>

#include "net-platform.h"

int main() {
    if (!platform_init()) {
        std::cerr << "Initialization failed\n";
        return 1;
    }

    Socket server = tcp_create();

    if (!valid_socket(server)) {
        std::cerr << "TCP creation failed\n";
        platform_shutdown();
        return 1;
    }

    if (!bind_port(server, TCP_PORT)) {
        std::cerr << "Bind failed\n";
        close_socket(server);
        platform_shutdown();
        return 1;
    }

    if (!listen_on(server, 5)) {
        std::cerr << "Listen failed\n";
        close_socket(server);
        platform_shutdown();
        return 1;
    }

    std::cout << "Waiting for client...\n";

    Result result;
    Address peer;

    Socket client = accept_client(server, &peer, &result);

    if (!valid_socket(client)) {
        std::cerr << "Accept failed\n";
        close_socket(server);
        platform_shutdown();
        return 1;
    }

    std::cout << "Connected to " << peer.to_string() << "\n";

    // Receive message
    char buffer[1024];

    IoResult received = tcp_recv(
        client, buffer, sizeof(buffer) - 1
    );

    if (received.result == Result::Ok && received.bytes > 0) {
        buffer[received.bytes] = '\0';
        std::cout << "Received: " << buffer;
    }
    else {
        std::cerr << "Receive failed\n";
    }

    // Send response
    const char response[] = "Hello from host!\n";

    IoResult sent = tcp_send(
        client, response, sizeof(response) - 1
    );

    if (sent.result == Result::Ok) {
        std::cout << "Response sent\n";
    }
    else {
        std::cerr << "Send failed\n";
    }

    close_socket(client);
    close_socket(server);

    platform_shutdown();

    return 0;
}