
#include "net-platform.h"

#include <iostream>
#include <string>
#include <vector>
#include <cstring>

// Test configuration
constexpr uint16_t TEST_PORT = UDP_PORT;
constexpr int BUFFER_SIZE = 2048;

// Convert a string into a UDP datagram
void send_message(Socket& socket, const Address& destination,
                  const std::string& message) {
    IoResult result = udp_send(
        socket,
        destination,
        reinterpret_cast<const uint8_t*>(message.data()),
        message.size()
    );

    if (result.result == Result::Ok) {
        std::cout << "[SEND] Sent " << result.bytes
                  << " bytes to " << destination.to_string() << "\n";
    } else {
        std::cout << "[SEND] Failed. Result: "
                  << static_cast<int>(result.result)
                  << ", OS error: " << result.os_error << "\n";
    }
}

// Attempt to receive one UDP datagram
void receive_message(Socket& socket) {
    uint8_t buffer[BUFFER_SIZE] = {};
    Address sender{};

    IoResult result = udp_recv(
        socket,
        buffer,
        sizeof(buffer),
        &sender
    );

    switch (result.result) {
        case Result::Ok: {
            std::string message(
                reinterpret_cast<char*>(buffer),
                result.bytes
            );

            std::cout << "[RECV] Received " << result.bytes
                      << " bytes from " << sender.to_string()
                      << "\nMessage: " << message << "\n";
            break;
        }

        case Result::WouldBlock:
            std::cout << "[RECV] No data available.\n";
            break;

        case Result::Closed:
            std::cout << "[RECV] Socket closed.\n";
            break;

        case Result::Reset:
            std::cout << "[RECV] Connection reset.\n";
            break;

        case Result::Ignorable:
            std::cout << "[RECV] Ignorable error.\n";
            break;

        case Result::Fatal:
            std::cout << "[RECV] Fatal error. OS error: "
                      << result.os_error << "\n";
            break;
    }
}

// Host mode: listens for UDP messages and echoes them back
void host_mode() {
    Socket socket = udp_create();

    if (!valid_socket(socket)) {
        std::cerr << "Failed to create UDP socket.\n";
        return;
    }

    if (!bind_port(socket, TEST_PORT)) {
        std::cerr << "Failed to bind UDP port " << TEST_PORT << "\n";
        close_socket(socket);
        return;
    }

    if (!set_nonblocking(socket)) {
        std::cerr << "Failed to configure nonblocking socket.\n";
        close_socket(socket);
        return;
    }

    std::cout << "\nUDP HOST RUNNING\n"
              << "Listening on port " << TEST_PORT << "\n"
              << "Waiting for messages...\n\n";

    bool running = true;

    while (running) {
        uint8_t buffer[BUFFER_SIZE] = {};
        Address sender{};

        IoResult result = udp_recv(
            socket,
            buffer,
            sizeof(buffer),
            &sender
        );

        if (result.result == Result::Ok) {
            std::string message(
                reinterpret_cast<char*>(buffer),
                result.bytes
            );

            std::cout << "[HOST] Received from "
                      << sender.to_string() << ": "
                      << message << "\n";

            if (message == "quit") {
                std::cout << "[HOST] Quit command received.\n";
                running = false;
                break;
            }

            std::string response = "Echo: " + message;

            send_message(socket, sender, response);
        }
        else if (result.result == Result::Fatal ||
                 result.result == Result::Reset) {
            std::cerr << "[HOST] Receive error: "
                      << result.os_error << "\n";
        }

        sleep_ms(10);
    }

    close_socket(socket);
    std::cout << "[HOST] Socket closed.\n";
}

// Client mode: sends messages and receives echoed responses
void client_mode(const std::string& hostname) {
    Socket socket = udp_create();

    if (!valid_socket(socket)) {
        std::cerr << "Failed to create UDP socket.\n";
        return;
    }

    if (!set_nonblocking(socket)) {
        std::cerr << "Failed to configure nonblocking socket.\n";
        close_socket(socket);
        return;
    }

    Address destination{};

    if (!resolve(hostname, TEST_PORT, destination)) {
        std::cerr << "Failed to resolve hostname: "
                  << hostname << "\n";
        close_socket(socket);
        return;
    }

    std::cout << "\nUDP CLIENT RUNNING\n"
              << "Destination: " << destination.to_string() << "\n\n";

    std::string message;

    while (true) {
        std::cout << "Enter message (quit to exit): ";
        std::getline(std::cin, message);

        if (message.empty()) {
            continue;
        }

        send_message(socket, destination, message);

        if (message == "quit") {
            break;
        }

        // Wait up to 2 seconds for the echo response
        uint64_t start = now_ms();
        bool received = false;

        while (now_ms() - start < 2000) {
            uint8_t buffer[BUFFER_SIZE] = {};
            Address sender{};

            IoResult result = udp_recv(
                socket,
                buffer,
                sizeof(buffer),
                &sender
            );

            if (result.result == Result::Ok) {
                std::string response(
                    reinterpret_cast<char*>(buffer),
                    result.bytes
                );

                std::cout << "[CLIENT] Received from "
                          << sender.to_string() << ": "
                          << response << "\n";

                received = true;
                break;
            }

            if (result.result == Result::Fatal ||
                result.result == Result::Reset) {
                std::cerr << "[CLIENT] Receive error: "
                          << result.os_error << "\n";
                break;
            }

            sleep_ms(10);
        }

        if (!received) {
            std::cout << "[CLIENT] Timed out waiting for response.\n";
        }

        std::cout << "\n";
    }

    close_socket(socket);
    std::cout << "[CLIENT] Socket closed.\n";
}

int main(int argc, char* argv[]) {
    if (!platform_init()) {
        std::cerr << "Platform initialization failed.\n";
        return 1;
    }

    if (argc < 2) {
        std::cout << "Usage:\n"
                  << "  udp-test host\n"
                  << "  udp-test client <hostname-or-IP>\n";

        platform_shutdown();
        return 1;
    }

    std::string mode = argv[1];

    if (mode == "host") {
        host_mode();
    }
    else if (mode == "client" && argc >= 3) {
        client_mode(argv[2]);
    }
    else {
        std::cerr << "Invalid arguments.\n";
    }

    platform_shutdown();
    return 0;
}
