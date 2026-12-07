
#include "net-platform.h"
#include "net-common.h"
#include "serialization.h"

#include <iostream>
#include <vector>
#include <cstdint>

// --------------------------------------------------
// UDP PACKET HELPERS
// --------------------------------------------------

// Serialize a UDP type into a packet
void build_udp_packet(uint8_t buffer[], size_t len, UdpType type) {
    Buffer_Writer writer = Buffer_Writer(buffer, len);

    write_udp_header(writer, type);
}

// Parse a received UDP packet
bool check_udp_packet(
    const uint8_t* data,
    size_t len,
    UdpType& type
) {
    UdpCheck check = parse_udp_type(data, len, type);

    if (check != UdpCheck::Ok) {
        std::cerr << "[ERROR] Invalid UDP packet. Error: "
                  << static_cast<int>(check) << "\n";
        return false;
    }

    return true;
}

// Send a packet with a given type
bool send_udp_packet(
    Socket& socket,
    const Address& destination,
    UdpType type
) {
    uint8_t buffer[MAX_UDP_SIZE];
    size_t len = MAX_UDP_SIZE;
    build_udp_packet(buffer, len, type);

    IoResult result = udp_send(
        socket,
        destination,
        buffer,
        len
    );

    if (result.result != Result::Ok) {
        std::cerr << "[SEND] Failed. OS error: "
                  << result.os_error << "\n";
        return false;
    }

    std::cout << "[SEND] Sent UDP type "
              << static_cast<int>(type)
              << " to " << destination.to_string() << "\n";

    return true;
}

// --------------------------------------------------
// HOST
// --------------------------------------------------

void host_mode() {
    Socket socket = udp_create();

    if (!valid_socket(socket)) {
        std::cerr << "Failed to create UDP socket.\n";
        return;
    }

    if (!bind_port(socket, UDP_PORT)) {
        std::cerr << "Failed to bind UDP port.\n";
        close_socket(socket);
        return;
    }

    if (!set_nonblocking(socket)) {
        std::cerr << "Failed to set nonblocking.\n";
        close_socket(socket);
        return;
    }

    std::cout << "\nUDP HOST RUNNING\n"
              << "Listening on port " << UDP_PORT << "\n\n";

    bool running = true;

    while (running) {
        uint8_t buffer[MAX_UDP_SIZE];
        Address sender{};

        IoResult result = udp_recv(
            socket,
            buffer,
            sizeof(buffer),
            &sender
        );

        if (result.result == Result::Ok) {
            UdpType type;

            if (!check_udp_packet(buffer, result.bytes, type))
                continue;

            std::cout << "[HOST] Received type "
                      << static_cast<int>(type)
                      << " from " << sender.to_string() << "\n";

            if (type == UdpType::Ping) {
                std::cout << "[HOST] Responding with PingReturn.\n";

                send_udp_packet(
                    socket,
                    sender,
                    UdpType::PingReturn
                );
            }
            else {
                std::cout << "[HOST] Unexpected packet type.\n";
            }
        }
        else if (result.result == Result::Fatal ||
                 result.result == Result::Reset) {
            std::cerr << "[HOST] Receive error: "
                      << result.os_error << "\n";
        }

        sleep_ms(10);
    }

    close_socket(socket);
}

// --------------------------------------------------
// CLIENT
// --------------------------------------------------

void client_mode(const std::string& hostname) {
    Socket socket = udp_create();

    if (!valid_socket(socket)) {
        std::cerr << "Failed to create UDP socket.\n";
        return;
    }

    if (!set_nonblocking(socket)) {
        std::cerr << "Failed to set nonblocking.\n";
        close_socket(socket);
        return;
    }

    Address destination{};

    if (!resolve(hostname, UDP_PORT, destination)) {
        std::cerr << "Failed to resolve hostname.\n";
        close_socket(socket);
        return;
    }

    std::cout << "\nUDP CLIENT RUNNING\n"
              << "Destination: " << destination.to_string()
              << "\n\n";

    while (true) {
        std::cout << "Press ENTER to send Ping (q to quit): ";

        std::string input;
        std::getline(std::cin, input);

        if (input == "q")
            break;

        // Send Ping
        if (!send_udp_packet(socket, destination, UdpType::Ping))
            continue;

        // Wait for PingReturn
        uint64_t start = now_ms();
        bool received = false;

        while (now_ms() - start < 2000) {
            uint8_t buffer[MAX_UDP_SIZE];
            Address sender{};

            IoResult result = udp_recv(
                socket,
                buffer,
                sizeof(buffer),
                &sender
            );

            if (result.result == Result::Ok) {
                UdpType type;

                if (!check_udp_packet(buffer, result.bytes, type))
                    continue;

                if (type == UdpType::PingReturn) {
                    std::cout << "[CLIENT] Received PingReturn from "
                              << sender.to_string() << "\n";
                    received = true;
                    break;
                }

                std::cout << "[CLIENT] Unexpected UDP type: "
                          << static_cast<int>(type) << "\n";
            }
            else if (result.result == Result::Fatal ||
                     result.result == Result::Reset) {
                std::cerr << "[CLIENT] Receive error: "
                          << result.os_error << "\n";
                break;
            }

            sleep_ms(10);
        }

        if (received)
            std::cout << "[SUCCESS] UDP Ping test passed!\n\n";
        else
            std::cout << "[TIMEOUT] No PingReturn received.\n\n";
    }

    close_socket(socket);
}

// --------------------------------------------------
// MAIN
// --------------------------------------------------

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
