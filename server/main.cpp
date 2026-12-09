#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <vector>

#include "GameState.h"
#include "Item.h"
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

int findFacingStation(
    GameState& game,
    int playerId
)
{
    Player& player = (playerId == 1)
        ? game.getPlayer1()
        : game.getPlayer2();

    int targetX = player.getX();
    int targetY = player.getY();

    switch (player.getFacing())
    {
        case Direction::Up:    targetY -= 1; break;
        case Direction::Down:  targetY += 1; break;
        case Direction::Left:  targetX -= 1; break;
        case Direction::Right: targetX += 1; break;
    }

    for (int stationId = 1;
         stationId <= MAX_STATIONS;
         stationId++)
    {
        Station* station = game.getStation(stationId);

        if (station != nullptr &&
            station->getX() == targetX &&
            station->getY() == targetY)
        {
            return stationId;
        }
    }

    return -1;
}

Player& getPlayerForId(
    GameState& game,
    int playerId
)
{
    return (playerId == 1)
        ? game.getPlayer1()
        : game.getPlayer2();
}

bool interact(
    GameState& game,
    int playerId
)
{
    int stationId =
        findFacingStation(
            game,
            playerId
        );

    if (stationId == -1)
    {
        return false;
    }

    Station* station =
        game.getStation(stationId);

    if (station == nullptr)
    {
        return false;
    }

    Player& player =
        getPlayerForId(
            game,
            playerId
        );

    if (station->getType() ==
        StationType::IngredientStation)
    {
        if (!player.isHoldingItem())
        {
            return game.takeIngredient(
                playerId,
                stationId,
                station->getIngredientType()
            );
        }

        return false;
    }

    if (station->getType() ==
        StationType::ChoppingStation)
    {
        if (station->isOccupied() &&
            !player.isHoldingItem())
        {
            if (game.handleAction(
                    playerId,
                    ActionType::Chop,
                    stationId))
            {
                return true;
            }

            return game.handleAction(
                playerId,
                ActionType::Pickup,
                stationId
            );
        }

        if (player.isHoldingItem() &&
            !station->isOccupied())
        {
            return game.handleAction(
                playerId,
                ActionType::Drop,
                stationId
            );
        }
    }

    if (station->getType() ==
        StationType::Stove)
    {
        if (station->isOccupied() &&
            !player.isHoldingItem())
        {
            if (game.handleAction(
                    playerId,
                    ActionType::Cook,
                    stationId))
            {
                return true;
            }

            return game.handleAction(
                playerId,
                ActionType::Pickup,
                stationId
            );
        }

        if (player.isHoldingItem() &&
            !station->isOccupied())
        {
            return game.handleAction(
                playerId,
                ActionType::Drop,
                stationId
            );
        }
    }

    if (station->getType() ==
        StationType::PlateStation)
    {
        if (player.isHoldingItem() &&
            station->isOccupied())
        {
            if (game.handleAction(
                    playerId,
                    ActionType::Plate,
                    stationId))
            {
                return true;
            }
        }

        if (!player.isHoldingItem() &&
            station->isOccupied())
        {
            return game.handleAction(
                playerId,
                ActionType::Pickup,
                stationId
            );
        }

        if (player.isHoldingItem() &&
            !station->isOccupied())
        {
            return game.handleAction(
                playerId,
                ActionType::Drop,
                stationId
            );
        }
    }


    if (station->getType() ==
        StationType::Counter)
    {
        // A plate can be assembled on any normal counter, not only at P.
        // If the counter already holds a plate and the chef is carrying
        // an ingredient, E adds that ingredient to the plate.
        if (player.isHoldingItem() &&
            station->isOccupied() &&
            station->getItem() != nullptr &&
            station->getItem()->getType() == ItemType::Plate &&
            player.getHeldItem() != nullptr &&
            player.getHeldItem()->getType() != ItemType::Plate)
        {
            return game.handleAction(
                playerId,
                ActionType::Plate,
                stationId
            );
        }

        if (player.isHoldingItem() &&
            !station->isOccupied())
        {
            return game.handleAction(
                playerId,
                ActionType::Drop,
                stationId
            );
        }

        if (!player.isHoldingItem() &&
            station->isOccupied())
        {
            return game.handleAction(
                playerId,
                ActionType::Pickup,
                stationId
            );
        }
    }

    if (station->getType() ==
        StationType::ServingStation)
    {
        // If the player is carrying a plate, one press both places
        // and submits a valid dish.
        if (player.isHoldingItem() &&
            !station->isOccupied())
        {
            if (!game.handleAction(
                    playerId,
                    ActionType::Drop,
                    stationId))
            {
                return false;
            }

            return game.handleAction(
                playerId,
                ActionType::Serve,
                stationId
            );
        }

        if (!player.isHoldingItem() &&
            station->isOccupied())
        {
            // First try to submit. If the recipe is invalid, let the
            // player recover the plate instead of trapping it here.
            if (game.handleAction(
                    playerId,
                    ActionType::Serve,
                    stationId))
            {
                return true;
            }

            return game.handleAction(
                playerId,
                ActionType::Pickup,
                stationId
            );
        }
    }

    return false;
}

void applyCommand(
    GameState& game,
    int playerId,
    NetCommand command
)
{
    switch (command)
    {
        case NetCommand::MoveUp:
            game.handleAction(
                playerId,
                ActionType::MoveUp
            );
            break;

        case NetCommand::MoveDown:
            game.handleAction(
                playerId,
                ActionType::MoveDown
            );
            break;

        case NetCommand::MoveLeft:
            game.handleAction(
                playerId,
                ActionType::MoveLeft
            );
            break;

        case NetCommand::MoveRight:
            game.handleAction(
                playerId,
                ActionType::MoveRight
            );
            break;

        case NetCommand::Interact:
            interact(game, playerId);
            break;

        case NetCommand::Lettuce:
            game.takeIngredient(
                playerId,
                1,
                ItemType::Lettuce
            );
            break;

        case NetCommand::Tomato:
            game.takeIngredient(
                playerId,
                2,
                ItemType::Tomato
            );
            break;

        case NetCommand::Bun:
            game.takeIngredient(
                playerId,
                3,
                ItemType::Bun
            );
            break;

        case NetCommand::Patty:
            game.takeIngredient(
                playerId,
                4,
                ItemType::Patty
            );
            break;

        case NetCommand::Hello:
        default:
            break;
    }
}

int main()
{
    GameState game;

    Item plate(
        10000,
        ItemType::Plate
    );

    game.placeItemAtStation(
        &plate,
        7
    );

    Network_API network(true);

    if (!network.is_valid())
    {
        std::cerr
            << "Could not initialize networking."
            << std::endl;
        return 1;
    }

    std::vector<short> clientIds;
    std::vector<Lobbied_Player> lobbyPlayers;

    bool gameStarted = false;

    bool udpReady[MAX_PLAYERS]{
        false,
        false
    };

    auto broadcastLobby =
        [&]()
        {
            for (short clientId : clientIds)
            {
                network.send_TCP_LobbyState(
                    lobbyPlayers,
                    clientId
                );
            }
        };

    auto removeLobbyPlayer =
        [&](short clientId)
        {
            lobbyPlayers.erase(
                std::remove_if(
                    lobbyPlayers.begin(),
                    lobbyPlayers.end(),
                    [&](const Lobbied_Player& player)
                    {
                        return player.id ==
                            clientId;
                    }
                ),
                lobbyPlayers.end()
            );
        };

    auto allPlayersReady =
        [&]()
        {
            if (lobbyPlayers.size() <
                static_cast<std::size_t>(
                    MAX_PLAYERS
                ))
            {
                return false;
            }

            for (const auto& player :
                 lobbyPlayers)
            {
                if (!player.ready)
                {
                    return false;
                }
            }

            return true;
        };

    std::cout
        << "Undercooked authoritative server running."
        << std::endl;

    std::cout
        << "TCP port: "
        << TCP_PORT
        << " | UDP port: "
        << UDP_PORT
        << std::endl;

    std::cout
        << "Waiting for up to "
        << MAX_PLAYERS
        << " clients..."
        << std::endl;

    auto lastFrame =
        std::chrono::steady_clock::now();

    auto lastSecond =
        std::chrono::steady_clock::now();

    auto lastBroadcast =
        std::chrono::steady_clock::now();

    while (true)
    {
        // --------------------------------------------------------
        // Accept players while the lobby is open.
        // --------------------------------------------------------
        if (!gameStarted &&
            clientIds.size() <
                static_cast<std::size_t>(
                    MAX_PLAYERS
                ))
        {
            short newClientId =
                network.TCP_connect_with_client();

            if (newClientId != INVALID_ID)
            {
                clientIds.push_back(
                    newClientId
                );

                std::cout
                    << "TCP client connected with network ID "
                    << newClientId
                    << " (Game Player "
                    << (newClientId + 1)
                    << ")"
                    << std::endl;
            }
        }

        std::vector<short>
            clientsWithTcpMessages;

        network.update(
            clientsWithTcpMessages
        );

        // --------------------------------------------------------
        // Clean up clients whose TCP connection was lost.
        // --------------------------------------------------------
        bool lobbyChanged = false;

        clientIds.erase(
            std::remove_if(
                clientIds.begin(),
                clientIds.end(),
                [&](short clientId)
                {
                    if (!network.client_removed(
                            clientId))
                    {
                        return false;
                    }

                    std::cout
                        << "Removing disconnected client "
                        << clientId
                        << std::endl;

                    int gamePlayerId =
                        static_cast<int>(
                            clientId
                        ) + 1;

                    if (gamePlayerId >= 1 &&
                        gamePlayerId <= MAX_PLAYERS)
                    {
                        udpReady[
                            gamePlayerId - 1
                        ] = false;
                    }

                    removeLobbyPlayer(
                        clientId
                    );

                    lobbyChanged = true;
                    return true;
                }
            ),
            clientIds.end()
        );

        if (lobbyChanged &&
            !gameStarted)
        {
            broadcastLobby();
        }

        // --------------------------------------------------------
        // TCP lobby/control channel.
        // --------------------------------------------------------
        for (short clientId :
             clientsWithTcpMessages)
        {
            if (network.client_removed(
                    clientId))
            {
                continue;
            }

            Frame frame{};

            while (network.next_TCP_message(
                frame,
                clientId))
            {
                TcpType type =
                    static_cast<TcpType>(
                        frame.type
                    );

                if (type ==
                    TcpType::Hello)
                {
                    TCP_Hello hello{};

                    if (!interpret_frame(
                            frame,
                            &hello))
                    {
                        continue;
                    }

                    std::cout
                        << "Hello from network client "
                        << clientId
                        << " ("
                        << hello.name
                        << ")"
                        << std::endl;

                    network.send_TCP_Welcome(
                        clientId
                    );

                    auto existing =
                        std::find_if(
                            lobbyPlayers.begin(),
                            lobbyPlayers.end(),
                            [&](const Lobbied_Player& player)
                            {
                                return player.id ==
                                    clientId;
                            }
                        );

                    if (existing ==
                        lobbyPlayers.end())
                    {
                        Lobbied_Player player{};
                        player.id = clientId;
                        player.name = hello.name;
                        player.ready = false;

                        lobbyPlayers.push_back(
                            player
                        );
                    }
                    else
                    {
                        existing->name =
                            hello.name;
                    }

                    broadcastLobby();
                }
                else if (type ==
                         TcpType::Ready)
                {
                    TCP_Ready ready{};

                    if (!interpret_frame(
                            frame,
                            &ready))
                    {
                        continue;
                    }

                    auto player =
                        std::find_if(
                            lobbyPlayers.begin(),
                            lobbyPlayers.end(),
                            [&](const Lobbied_Player& candidate)
                            {
                                return candidate.id ==
                                    clientId;
                            }
                        );

                    if (player !=
                        lobbyPlayers.end())
                    {
                        player->ready =
                            ready.ready;

                        std::cout
                            << player->name
                            << " is ready."
                            << std::endl;

                        broadcastLobby();
                    }

                    if (!gameStarted &&
                        allPlayersReady())
                    {
                        std::cout
                            << "All players ready. Starting game."
                            << std::endl;

                        for (short id :
                             clientIds)
                        {
                            network.send_TCP_Start(
                                game.getMap(),
                                id
                            );
                        }

                        gameStarted = true;
                    }
                }
                else if (type ==
                         TcpType::Leave)
                {
                    TCP_Leave leave{};

                    interpret_frame(
                        frame,
                        &leave
                    );

                    std::cout
                        << "Client "
                        << clientId
                        << " requested to leave."
                        << std::endl;

                    for (short otherId :
                         clientIds)
                    {
                        if (otherId ==
                            clientId)
                        {
                            continue;
                        }

                        network.send_TCP_PlayerLeft(
                            LeaveReason::Quit,
                            clientId,
                            otherId
                        );
                    }

                    removeLobbyPlayer(
                        clientId
                    );

                    network.remove_client(
                        LeaveReason::Quit,
                        clientId
                    );

                    break;
                }
                else if (type ==
                         TcpType::Ping)
                {
                    network.send_TCP_PingReturn(
                        clientId
                    );
                }
            }
        }

        // Remove clients explicitly removed while handling Leave.
        const std::size_t clientsBeforeCleanup =
            clientIds.size();

        clientIds.erase(
            std::remove_if(
                clientIds.begin(),
                clientIds.end(),
                [&](short clientId)
                {
                    if (!network.client_removed(
                            clientId))
                    {
                        return false;
                    }

                    int gamePlayerId =
                        static_cast<int>(
                            clientId
                        ) + 1;

                    if (gamePlayerId >= 1 &&
                        gamePlayerId <= MAX_PLAYERS)
                    {
                        udpReady[
                            gamePlayerId - 1
                        ] = false;
                    }

                    removeLobbyPlayer(
                        clientId
                    );

                    std::cout
                        << "Removing disconnected client "
                        << clientId
                        << std::endl;

                    return true;
                }
            ),
            clientIds.end()
        );

        if (!gameStarted &&
            clientIds.size() !=
                clientsBeforeCleanup)
        {
            broadcastLobby();
        }

        // --------------------------------------------------------
        // No UDP gameplay until the lobby has started the game.
        // --------------------------------------------------------
        if (gameStarted)
        {
            for (short clientId :
                 clientIds)
            {
                Datagram datagram{};

                while (network.next_UDP_message(
                    datagram,
                    clientId))
                {
                    UdpType type =
                        static_cast<UdpType>(
                            datagram.type
                        );

                    if (type ==
                        UdpType::Input)
                    {
                        UDP_InputPacket input{};

                        if (!interpret_datagram(
                                datagram,
                                &input))
                        {
                            continue;
                        }

                        int gamePlayerId =
                            static_cast<int>(
                                clientId
                            ) + 1;

                        if (gamePlayerId < 1 ||
                            gamePlayerId >
                                MAX_PLAYERS)
                        {
                            continue;
                        }

                        udpReady[
                            gamePlayerId - 1
                        ] = true;

                        NetCommand command =
                            static_cast<
                                NetCommand
                            >(
                                input.flags
                            );

                        applyCommand(
                            game,
                            gamePlayerId,
                            command
                        );
                    }
                    else if (type ==
                             UdpType::Ping)
                    {
                        network.send_UDP_PingReturn(
                            clientId
                        );
                    }
                }
            }
        }

        auto now =
            std::chrono::steady_clock::now();

        float deltaTime =
            std::chrono::duration<float>(
                now - lastFrame
            ).count();

        lastFrame = now;

        if (gameStarted)
        {
            game.updatePlayerActions(
                deltaTime
            );

            if (std::chrono::duration_cast<
                    std::chrono::milliseconds>(
                        now - lastSecond
                    ).count() >= 1000)
            {
                game.updateCookingTimers(1);
                game.updateOrders(1);
                lastSecond = now;
            }

            if (std::chrono::duration_cast<
                    std::chrono::milliseconds>(
                        now - lastBroadcast
                    ).count() >= 50)
            {
                GameSnapshot snapshot =
                    game.getSnapshot();

                for (short clientId :
                     clientIds)
                {
                    int gamePlayerId =
                        static_cast<int>(
                            clientId
                        ) + 1;

                    if (gamePlayerId < 1 ||
                        gamePlayerId >
                            MAX_PLAYERS)
                    {
                        continue;
                    }

                    if (!udpReady[
                            gamePlayerId - 1])
                    {
                        continue;
                    }

                    network.send_UDP_Snapshot(
                        snapshot,
                        clientId
                    );
                }

                lastBroadcast = now;
            }
        }

        sleep_ms(1);
    }

    network.close();
    return 0;
}
