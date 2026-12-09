#include <chrono>
#include <cstdint>
#include <iostream>
#include <vector>
#include <algorithm>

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

    // Plate must exist at the plate station for recipes.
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

    // We only start sending snapshots to a client after receiving
    // at least one UDP Input datagram from it. This avoids sending
    // to an endpoint before UDP registration has completed.
    bool udpReady[MAX_PLAYERS]{
        false,
        false
    };

    while (true)
    {
        // --------------------------------------------------------
        // Accept new TCP clients.
        // Network_API assigns IDs 0 and 1.
        // GameState uses IDs 1 and 2, so gamePlayerId = clientId + 1.
        // --------------------------------------------------------
        if (clientIds.size() <
            static_cast<std::size_t>(MAX_PLAYERS))
        {
            short newClientId =
                network.TCP_connect_with_client();

            if (newClientId != INVALID_ID)
            {
                clientIds.push_back(newClientId);

                std::cout
                    << "TCP client connected with network ID "
                    << newClientId
                    << " (Game Player "
                    << (newClientId + 1)
                    << ")"
                    << std::endl;
            }
        }

        // Poll TCP and UDP sockets owned by Network_API.
        std::vector<short> clientsWithTcpMessages;
        network.update(clientsWithTcpMessages);

        // Remove disconnected clients from our local client ID list.
        clientIds.erase(
            std::remove_if(
                clientIds.begin(),
                clientIds.end(),
                [&](short clientId)
                {
                    if (network.client_removed(clientId))
                    {
                        std::cout
                            << "Removing disconnected client "
                            << clientId
                            << std::endl;

                        int gamePlayerId =
                            static_cast<int>(clientId) + 1;

                        if (gamePlayerId >= 1 &&
                            gamePlayerId <= MAX_PLAYERS)
                        {
                            udpReady[gamePlayerId - 1] = false;
                        }

                        return true;
                    }

                    return false;
                }
            ),
            clientIds.end()
        );

        // --------------------------------------------------------
        // Process TCP control messages.
        // Expected startup:
        // Client Hello -> Server Welcome -> Server Start(Map)
        // --------------------------------------------------------
        for (short clientId : clientsWithTcpMessages)
        {
            Frame frame{};

            while (network.next_TCP_message(
                frame,
                clientId))
            {
                TcpType type =
                    static_cast<TcpType>(
                        frame.type
                    );

                if (type == TcpType::Hello)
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

                    network.send_TCP_Start(
                        game.getMap(),
                        clientId
                    );
                }
                else if (type == TcpType::Ready)
                {
                    TCP_Ready ready{};
                    interpret_frame(
                        frame,
                        &ready
                    );
                }
                else if (type == TcpType::Leave)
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

                    network.remove_client(
                        LeaveReason::Quit,
                        clientId
                    );
                    
                    break;
                }
                else if (type == TcpType::Ping)
                {
                    network.send_TCP_PingReturn(
                        clientId
                    );
                }
            }
        }

        // Remove clients that were disconnected or explicitly left
        // before processing UDP for this frame.
        clientIds.erase(
            std::remove_if(
                clientIds.begin(),
                clientIds.end(),
                [&](short clientId)
                {
                    if (!network.client_removed(clientId))
                    {
                        return false;
                    }

                    std::cout
                        << "Removing disconnected client "
                        << clientId
                        << std::endl;

                    int gamePlayerId =
                        static_cast<int>(clientId) + 1;

                    if (gamePlayerId >= 1 &&
                        gamePlayerId <= MAX_PLAYERS)
                    {
                        udpReady[gamePlayerId - 1] =
                            false;
                    }

                    return true;
                }
            ),
            clientIds.end()
        );

        // --------------------------------------------------------
        // Process UDP gameplay input.
        // Registration/ACK is handled internally by Network_API.
        // --------------------------------------------------------
        for (short clientId : clientIds)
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

                if (type == UdpType::Input)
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
                        gamePlayerId > MAX_PLAYERS)
                    {
                        continue;
                    }

                    udpReady[gamePlayerId - 1] =
                        true;

                    NetCommand command =
                        static_cast<NetCommand>(
                            input.flags
                        );

                    applyCommand(
                        game,
                        gamePlayerId,
                        command
                    );
                }
                else if (type == UdpType::Ping)
                {
                    network.send_UDP_PingReturn(
                        clientId
                    );
                }
            }
        }

        // --------------------------------------------------------
        // Update authoritative game state.
        // --------------------------------------------------------
        auto now =
            std::chrono::steady_clock::now();

        float deltaTime =
            std::chrono::duration<float>(
                now - lastFrame
            ).count();

        lastFrame = now;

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

        // --------------------------------------------------------
        // Send authoritative snapshots over UDP.
        // --------------------------------------------------------
        if (std::chrono::duration_cast<
                std::chrono::milliseconds>(
                    now - lastBroadcast
                ).count() >= 50)
        {
            GameSnapshot snapshot =
                game.getSnapshot();

            for (short clientId : clientIds)
            {
                int gamePlayerId =
                    static_cast<int>(
                        clientId
                    ) + 1;

                if (gamePlayerId < 1 ||
                    gamePlayerId > MAX_PLAYERS)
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

        sleep_ms(1);
    }

    network.close();
    return 0;
}
