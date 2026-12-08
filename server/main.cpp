#include <chrono>
#include <cstdint>
#include <iostream>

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

bool sendSnapshot(
    Socket& udpSocket,
    const Address& destination,
    const GameState& game
)
{
    GameSnapshot snapshot =
        game.getSnapshot();

    UDP_Snapshot protocolSnapshot =
        to_protocol(snapshot);

    uint8_t packet[MAX_UDP_SIZE]{};

    packet[0] =
        static_cast<uint8_t>(
            UdpType::Snapshot
        );

    Buffer_Writer writer(
        packet + 1,
        MAX_UDP_SIZE - 1
    );

    encode(
        writer,
        protocolSnapshot
    );

    if (!writer.ok())
    {
        return false;
    }

    IoResult sent =
        udp_send(
            udpSocket,
            packet,
            writer.size() + 1,
            destination
        );

    return sent.result == Result::Ok;
}

int main()
{
    if (!platform_init())
    {
        std::cerr
            << "Network platform initialization failed."
            << std::endl;
        return 1;
    }

    Socket udpSocket =
        udp_create();

    if (!valid_socket(udpSocket))
    {
        std::cerr
            << "Could not create UDP socket."
            << std::endl;

        platform_shutdown();
        return 1;
    }

    if (!bind_port(
            udpSocket,
            UDP_PORT))
    {
        std::cerr
            << "Could not bind UDP port "
            << UDP_PORT
            << std::endl;

        close_socket(udpSocket);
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

    Address playerAddress[MAX_PLAYERS]{};
    bool playerConnected[MAX_PLAYERS]{
        false,
        false
    };

    std::cout
        << "Undercooked authoritative server running on UDP port "
        << UDP_PORT
        << std::endl;

    auto lastFrame =
        std::chrono::steady_clock::now();

    auto lastSecond =
        std::chrono::steady_clock::now();

    auto lastBroadcast =
        std::chrono::steady_clock::now();

    while (true)
    {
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

            if (received.result ==
                Result::WouldBlock)
            {
                break;
            }

            if (received.result !=
                Result::Ok)
            {
                break;
            }

            if (received.bytes < 3)
            {
                continue;
            }

            if (packet[0] !=
                static_cast<uint8_t>(
                    UdpType::Input))
            {
                continue;
            }

            int playerId =
                static_cast<int>(
                    packet[1]
                );

            if (playerId < 1 ||
                playerId > MAX_PLAYERS)
            {
                continue;
            }

            int playerIndex =
                playerId - 1;

            if (!playerConnected[playerIndex] ||
                playerAddress[playerIndex] != from)
            {
                playerAddress[playerIndex] =
                    from;

                playerConnected[playerIndex] =
                    true;

                std::cout
                    << "Player "
                    << playerId
                    << " registered from "
                    << from.to_string()
                    << std::endl;
            }

            NetCommand command =
                static_cast<NetCommand>(
                    packet[2]
                );

            applyCommand(
                game,
                playerId,
                command
            );
        }

        if (std::chrono::duration_cast<
                std::chrono::milliseconds>(
                    now - lastBroadcast
                ).count() >= 50)
        {
            for (int i = 0;
                 i < MAX_PLAYERS;
                 i++)
            {
                if (!playerConnected[i])
                {
                    continue;
                }

                sendSnapshot(
                    udpSocket,
                    playerAddress[i],
                    game
                );
            }

            lastBroadcast = now;
        }

        sleep_ms(1);
    }

    close_socket(udpSocket);
    platform_shutdown();

    return 0;
}
