#include <SFML/Graphics.hpp>

#include <cstdint>
#include <iostream>
#include <string>

#include "GameRenderer.h"
#include "GameSnapshot.h"
#include "Settings.h"
#include "api.h"
#include "net-platform.h"
#include "packetmaker.h"
#include "protocol.h"
#include "serialization.h"

enum class NetCommand : uint8_t
{
    Hello = 0,
    MoveUp,
    MoveDown,
    MoveLeft,
    MoveRight,
    Interact,
    Lettuce,
    Tomato,
    Bun,
    Patty
};

bool sendCommand(
    Socket& udpSocket,
    const Address& server,
    uint8_t playerId,
    NetCommand command
)
{
    uint8_t packet[3];

    packet[0] = static_cast<uint8_t>(UdpType::Input);
    packet[1] = playerId;
    packet[2] = static_cast<uint8_t>(command);

    IoResult sent =
        udp_send(
            udpSocket,
            server,
            packet,
            sizeof(packet)
        );

    return sent.result == Result::Ok;
}

bool receiveLatestSnapshot(
    Socket& udpSocket,
    GameSnapshot& latestSnapshot
)
{
    bool receivedAny = false;

    while (true)
    {
        uint8_t packet[MAX_UDP_SIZE]{};
        Address from{};

        IoResult received =
            udp_recv(
                udpSocket,
                packet,
                sizeof(packet),
                &from
            );

        if (received.result == Result::WouldBlock)
        {
            break;
        }

        if (received.result != Result::Ok)
        {
            break;
        }

        if (received.bytes < 2)
        {
            continue;
        }

        if (packet[0] !=
            static_cast<uint8_t>(UdpType::Snapshot))
        {
            continue;
        }

        Buffer_Reader reader(
            packet + 1,
            static_cast<size_t>(received.bytes - 1)
        );

        UDP_Snapshot protocolSnapshot{};
        decode(reader, protocolSnapshot);

        if (!reader.ok())
        {
            continue;
        }

        latestSnapshot =
            from_protocol(protocolSnapshot);

        receivedAny = true;
    }

    return receivedAny;
}

int main(int argc, char* argv[])
{
    std::string hostname = "127.0.0.1";
    uint8_t playerId = 1;

    if (argc >= 2)
    {
        hostname = argv[1];
    }

    if (argc >= 3)
    {
        int requestedPlayer = std::stoi(argv[2]);

        if (requestedPlayer == 1 ||
            requestedPlayer == 2)
        {
            playerId =
                static_cast<uint8_t>(
                    requestedPlayer
                );
        }
    }

    if (!platform_init())
    {
        std::cerr
            << "Network platform initialization failed."
            << std::endl;
        return 1;
    }

    Socket udpSocket = udp_create();

    if (!valid_socket(udpSocket))
    {
        std::cerr
            << "Could not create UDP socket."
            << std::endl;
        platform_shutdown();
        return 1;
    }

    if (!set_nonblocking(udpSocket))
    {
        std::cerr
            << "Could not set UDP socket nonblocking."
            << std::endl;
        close_socket(udpSocket);
        platform_shutdown();
        return 1;
    }

    Address server{};

    if (!resolve(
            hostname,
            UDP_PORT,
            server))
    {
        std::cerr
            << "Could not resolve server: "
            << hostname
            << std::endl;

        close_socket(udpSocket);
        platform_shutdown();
        return 1;
    }

    std::cout
        << "Connecting gameplay client to "
        << server.to_string()
        << " as Player "
        << static_cast<int>(playerId)
        << std::endl;

    // First packet registers this UDP endpoint with the server.
    sendCommand(
        udpSocket,
        server,
        playerId,
        NetCommand::Hello
    );

    constexpr int TILE_SIZE = 64;

    sf::RenderWindow window(
        sf::VideoMode(
            940, 600
        ),
        "Undercooked - Network Client"
    );

    window.setFramerateLimit(60);

    GameRenderer renderer;
    renderer.setLocalPlayerId(static_cast<int>(playerId));

    GameSnapshot latestSnapshot{};
    latestSnapshot.playerCount = 0;

    sf::Clock frameClock;
    sf::Clock registrationClock;

    bool hasSnapshot = false;

    while (window.isOpen())
    {
        float deltaTime =
            frameClock.restart().asSeconds();

        sf::Event event{};

        while (window.pollEvent(event))
        {
            if (event.type ==
                sf::Event::Closed)
            {
                window.close();
            }

            if (event.type !=
                sf::Event::KeyPressed)
            {
                continue;
            }

            NetCommand command =
                NetCommand::Hello;

            bool shouldSend = true;

            switch (event.key.code)
            {
                case sf::Keyboard::W:
                case sf::Keyboard::Up:
                    command = NetCommand::MoveUp;
                    break;

                case sf::Keyboard::S:
                case sf::Keyboard::Down:
                    command = NetCommand::MoveDown;
                    break;

                case sf::Keyboard::A:
                case sf::Keyboard::Left:
                    command = NetCommand::MoveLeft;
                    break;

                case sf::Keyboard::D:
                case sf::Keyboard::Right:
                    command = NetCommand::MoveRight;
                    break;

                case sf::Keyboard::E:
                    command = NetCommand::Interact;
                    break;

                case sf::Keyboard::Num1:
                    command = NetCommand::Lettuce;
                    break;

                case sf::Keyboard::Num2:
                    command = NetCommand::Tomato;
                    break;

                case sf::Keyboard::Num3:
                    command = NetCommand::Bun;
                    break;

                case sf::Keyboard::Num4:
                    command = NetCommand::Patty;
                    break;

                case sf::Keyboard::Escape:
                    window.close();
                    shouldSend = false;
                    break;

                default:
                    shouldSend = false;
                    break;
            }

            if (shouldSend)
            {
                sendCommand(
                    udpSocket,
                    server,
                    playerId,
                    command
                );
            }
        }

        // Re-register periodically until the first snapshot arrives.
        if (!hasSnapshot &&
            registrationClock.getElapsedTime().asSeconds()
                >= 1.0f)
        {
            sendCommand(
                udpSocket,
                server,
                playerId,
                NetCommand::Hello
            );

            registrationClock.restart();
        }

        if (receiveLatestSnapshot(
                udpSocket,
                latestSnapshot))
        {
            if (!hasSnapshot)
            {
                std::cout
                    << "Receiving authoritative snapshots."
                    << std::endl;
            }

            hasSnapshot = true;
        }

        if (hasSnapshot)
        {
            renderer.update(
                latestSnapshot,
                deltaTime
            );
        }

        window.clear(
            sf::Color(35, 38, 42)
        );

        if (hasSnapshot)
        {
            renderer.render(
                window,
                latestSnapshot
            );
        }

        window.display();
    }

    close_socket(udpSocket);
    platform_shutdown();

    return 0;
}
