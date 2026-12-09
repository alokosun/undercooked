#include <SFML/Graphics.hpp>

#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#include "GameRenderer.h"
#include "GameSnapshot.h"
#include "Settings.h"
#include "api.h"
#include "protocol.h"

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

int main(int argc, char* argv[])
{
    std::string hostname =
        "127.0.0.1";

    std::string playerName =
        "Player";

    if (argc >= 2)
    {
        hostname = argv[1];
    }

    if (argc >= 3)
    {
        playerName = argv[2];
    }

    Network_API network(false);

    if (!network.is_valid())
    {
        std::cerr
            << "Could not initialize networking."
            << std::endl;
        return 1;
    }

    if (!network.TCP_connect_to_server(
            hostname))
    {
        std::cerr
            << "TCP connection failed."
            << std::endl;

        network.close();
        return 1;
    }

    if (!network.send_TCP_Hello(
            playerName))
    {
        std::cerr
            << "Could not queue TCP Hello."
            << std::endl;

        network.close();
        return 1;
    }

    std::cout
        << "Connected to "
        << hostname
        << ". Waiting for Welcome and Start..."
        << std::endl;

    sf::RenderWindow window(
        sf::VideoMode(
            940,
            600
        ),
        "Undercooked - Network Client"
    );

    window.setFramerateLimit(60);

    GameRenderer renderer;

    GameSnapshot latestSnapshot{};
    latestSnapshot.playerCount = 0;

    sf::Clock frameClock;
    sf::Clock registrationProbeClock;

    bool receivedWelcome = false;
    bool receivedStart = false;
    bool hasSnapshot = false;

    int localGamePlayerId = 0;

    Map serverMap{};

    while (window.isOpen())
    {
        float deltaTime =
            frameClock.restart().asSeconds();

        // --------------------------------------------------------
        // Let Network_API receive/flush TCP and handle UDP
        // registration internally.
        // --------------------------------------------------------
        std::vector<short> tcpMessages;
        network.update(tcpMessages);

        // Client-side TCP messages all come from the server,
        // so no client ID argument is needed here.
        Frame frame{};

        while (network.next_TCP_message(
            frame))
        {
            TcpType type =
                static_cast<TcpType>(
                    frame.type
                );

            if (type == TcpType::Welcome)
            {
                TCP_Welcome welcome{};

                if (interpret_frame(
                        frame,
                        &welcome))
                {
                    // Grace's network IDs are 0/1.
                    // GameState/rendering IDs are 1/2.
                    localGamePlayerId =
                        static_cast<int>(
                            welcome.id
                        ) + 1;

                    receivedWelcome = true;

                    std::cout
                        << "Assigned as Game Player "
                        << localGamePlayerId
                        << std::endl;

                    // Keep this if your current GameRenderer has
                    // setLocalPlayerId(). If it does not, remove
                    // this one line; networking does not depend on it.
                    renderer.setLocalPlayerId(
                        localGamePlayerId
                    );
                }
            }
            else if (type ==
                     TcpType::Start)
            {
                if (interpret_frame(
                        frame,
                        &serverMap))
                {
                    receivedStart = true;

                    std::cout
                        << "Received starting map: "
                        << serverMap.getWidth()
                        << "x"
                        << serverMap.getHeight()
                        << std::endl;
                }
            }
            else if (type ==
                     TcpType::Reject)
            {
                TCP_Reject reject{};

                interpret_frame(
                    frame,
                    &reject
                );

                std::cerr
                    << "Server rejected connection."
                    << std::endl;

                window.close();
            }
            else if (type ==
                     TcpType::Ping)
            {
                network.send_TCP_PingReturn();
            }
        }

        // --------------------------------------------------------
        // SFML input -> UDP_InputPacket through Network_API.
        // --------------------------------------------------------
        sf::Event event{};

        while (window.pollEvent(event))
        {
            if (event.type ==
                sf::Event::Closed)
            {
                window.close();
                continue;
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
                    command =
                        NetCommand::MoveUp;
                    break;

                case sf::Keyboard::S:
                case sf::Keyboard::Down:
                    command =
                        NetCommand::MoveDown;
                    break;

                case sf::Keyboard::A:
                case sf::Keyboard::Left:
                    command =
                        NetCommand::MoveLeft;
                    break;

                case sf::Keyboard::D:
                case sf::Keyboard::Right:
                    command =
                        NetCommand::MoveRight;
                    break;

                case sf::Keyboard::E:
                    command =
                        NetCommand::Interact;
                    break;

                case sf::Keyboard::Num1:
                    command =
                        NetCommand::Lettuce;
                    break;

                case sf::Keyboard::Num2:
                    command =
                        NetCommand::Tomato;
                    break;

                case sf::Keyboard::Num3:
                    command =
                        NetCommand::Bun;
                    break;

                case sf::Keyboard::Num4:
                    command =
                        NetCommand::Patty;
                    break;

                case sf::Keyboard::Escape:
                    window.close();
                    shouldSend = false;
                    break;

                default:
                    shouldSend = false;
                    break;
            }

            if (shouldSend &&
                receivedWelcome &&
                receivedStart)
            {
                network.send_UDP_Input(
                    static_cast<uint8_t>(
                        command
                    )
                );
            }
        }

        // Send a harmless Input(Hello=0) periodically until the
        // first snapshot arrives. This gives the server a positive
        // signal that UDP registration is complete and prevents it
        // from sending snapshots to an unregistered endpoint.
        if (receivedWelcome &&
            receivedStart &&
            !hasSnapshot &&
            registrationProbeClock
                .getElapsedTime()
                .asSeconds() >= 0.5f)
        {
            network.send_UDP_Input(
                static_cast<uint8_t>(
                    NetCommand::Hello
                )
            );

            registrationProbeClock.restart();
        }

        // --------------------------------------------------------
        // Receive authoritative snapshots through Network_API.
        // --------------------------------------------------------
        Datagram datagram{};

        while (network.next_UDP_message(
            datagram))
        {
            UdpType type =
                static_cast<UdpType>(
                    datagram.type
                );

            if (type ==
                UdpType::Snapshot)
            {
                GameSnapshot snapshot{};

                if (interpret_datagram(
                        datagram,
                        &snapshot))
                {
                    latestSnapshot =
                        snapshot;

                    if (!hasSnapshot)
                    {
                        std::cout
                            << "Receiving authoritative snapshots."
                            << std::endl;
                    }

                    hasSnapshot = true;
                }
            }
            else if (type ==
                     UdpType::Ping)
            {
                network.send_UDP_PingReturn();
            }
        }

        if (hasSnapshot)
        {
            renderer.update(
                latestSnapshot,
                deltaTime
            );
        }

        window.clear(
            sf::Color(
                35,
                38,
                42
            )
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

    // Queue a clean TCP leave message, give Network_API one update
    // to flush it, then close both TCP and UDP sockets.
    network.send_TCP_Leave();

    std::vector<short> finalMessages;
    network.update(finalMessages);

    network.close();

    return 0;
}
