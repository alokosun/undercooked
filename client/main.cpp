#include <SFML/Graphics.hpp>

#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#include "GameRenderer.h"
#include "LobbyRenderer.h"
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
        << ". Waiting for lobby..."
        << std::endl;

    sf::RenderWindow window(
        sf::VideoMode(
            940,
            600
        ),
        "Undercooked"
    );

    window.setFramerateLimit(60);

    GameRenderer renderer;
    LobbyRenderer lobbyRenderer;

    std::vector<Lobbied_Player>
        lobbyPlayers;

    GameSnapshot latestSnapshot{};
    latestSnapshot.playerCount = 0;

    sf::Clock frameClock;
    sf::Clock registrationProbeClock;

    bool receivedWelcome = false;
    bool receivedStart = false;
    bool hasSnapshot = false;
    bool readySent = false;

    short localNetworkId =
        INVALID_ID;

    int localGamePlayerId = 0;

    Map serverMap{};

    while (window.isOpen())
    {
        float deltaTime =
            frameClock.restart().asSeconds();

        lobbyRenderer.update(
            deltaTime
        );

        // --------------------------------------------------------
        // Networking update.
        // TCP carries lobby/start messages.
        // UDP registration is handled internally by Network_API.
        // --------------------------------------------------------
        std::vector<short> tcpMessages;
        network.update(tcpMessages);

        Frame frame{};

        while (network.next_TCP_message(
            frame))
        {
            TcpType type =
                static_cast<TcpType>(
                    frame.type
                );

            if (type ==
                TcpType::Welcome)
            {
                TCP_Welcome welcome{};

                if (interpret_frame(
                        frame,
                        &welcome))
                {
                    localNetworkId =
                        static_cast<short>(
                            welcome.id
                        );

                    localGamePlayerId =
                        static_cast<int>(
                            welcome.id
                        ) + 1;

                    receivedWelcome = true;

                    renderer.setLocalPlayerId(
                        localGamePlayerId
                    );

                    std::cout
                        << "Assigned as Game Player "
                        << localGamePlayerId
                        << std::endl;
                }
            }
            else if (type ==
                     TcpType::LobbyState)
            {
                std::vector<Lobbied_Player>
                    updatedLobby;

                if (interpret_frame(
                        frame,
                        &updatedLobby))
                {
                    lobbyPlayers =
                        updatedLobby;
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
                     TcpType::PlayerLeft)
            {
                TCP_PlayerLeft left{};

                if (interpret_frame(
                        frame,
                        &left))
                {
                    std::cout
                        << "Player "
                        << static_cast<int>(
                            left.id
                        )
                        << " left the lobby."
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
        // Input.
        // Before Start: lobby controls only.
        // After Start: normal gameplay controls.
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

            if (!receivedStart)
            {
                if ((event.key.code ==
                        sf::Keyboard::Enter ||
                     event.key.code ==
                        sf::Keyboard::R) &&
                    receivedWelcome &&
                    !readySent)
                {
                    if (network.send_TCP_Ready())
                    {
                        readySent = true;

                        std::cout
                            << "Ready!"
                            << std::endl;
                    }
                }
                else if (event.key.code ==
                         sf::Keyboard::Escape)
                {
                    window.close();
                }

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

            if (shouldSend)
            {
                network.send_UDP_Input(
                    static_cast<uint8_t>(
                        command
                    )
                );
            }
        }

        // --------------------------------------------------------
        // Once Start arrives, send a harmless input until the
        // first authoritative snapshot arrives. This confirms
        // UDP registration is complete on the server.
        // --------------------------------------------------------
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
        // Gameplay snapshots.
        // --------------------------------------------------------
        if (receivedStart)
        {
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
        }

        // --------------------------------------------------------
        // Render lobby until the server sends Start.
        // --------------------------------------------------------
        if (!receivedStart)
        {
            lobbyRenderer.render(
                window,
                lobbyPlayers,
                localNetworkId,
                readySent
            );

            continue;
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

    network.send_TCP_Leave();

    std::vector<short> finalMessages;
    network.update(finalMessages);

    network.close();

    return 0;
}
