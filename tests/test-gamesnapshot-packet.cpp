// Author: Grace / updated for current GameSnapshot implementation
// Tests player action timing and GameSnapshot encode/decode.

#include <iostream>
#include <iomanip>

#include "packetmaker.h"
#include "protocol.h"
#include "serialization.h"
#include "api.h"
#include "GameState.h"
#include "Item.h"
#include "Player.h"
#include "Settings.h"
#include "string_helpers.cpp"

constexpr int BUFFER_CAPACITY = 80;

int main()
{
    // ============================================================
    // PLAYER ACTION TIMER TEST
    // ============================================================

    std::cout << "=== Player Action Timer Test ===" << std::endl;

    Player actionTestPlayer(99, 0.0f, 0.0f);

    actionTestPlayer.startAction(
        PlayerAction::Chopping,
        0.5f
    );

    std::cout
        << "Action starts as chopping: "
        << (actionTestPlayer.getCurrentAction() ==
                    PlayerAction::Chopping
                ? "PASS"
                : "FAIL")
        << std::endl;

    actionTestPlayer.updateAction(0.25f);

    std::cout
        << "Action still active after 0.25 sec: "
        << (actionTestPlayer.getCurrentAction() ==
                    PlayerAction::Chopping
                ? "PASS"
                : "FAIL")
        << std::endl;

    actionTestPlayer.updateAction(0.25f);

    std::cout
        << "Action returns to idle after 0.5 sec: "
        << (actionTestPlayer.getCurrentAction() ==
                    PlayerAction::Idle
                ? "PASS"
                : "FAIL")
        << std::endl;


    // ============================================================
    // GAME SNAPSHOT PACKET TEST
    // ============================================================

    std::cout << std::endl;
    std::cout << "=== Game Snapshot Packet Test ===" << std::endl;

    std::cout
        << "Buffer Capacity: "
        << BUFFER_CAPACITY
        << std::endl;

    uint8_t BUFFER[BUFFER_CAPACITY]{};

    Buffer_Writer w(
        BUFFER,
        BUFFER_CAPACITY
    );

    Buffer_Reader r(
        BUFFER,
        BUFFER_CAPACITY
    );

    GameSnapshot test{};


    // ------------------------------------------------------------
    // Players
    // ------------------------------------------------------------

    std::cout
        << "Player Test: sending player 67 with position "
        << "(-67, -67) holding a tomato"
        << std::endl;

    test.playerCount = 2;

    test.players[0] = PlayerSnapshot {
        67,
        -67,
        -67,
        ItemType::Tomato,
        Direction::Left,
        PlayerAction::Chopping
    };

    test.players[1] = PlayerSnapshot {
        1,
        69,
        69,
        ItemType::Plate,
        Direction::Right,
        PlayerAction::Cooking
    };


    // ------------------------------------------------------------
    // Stations
    //
    // Only relevant/occupied stations are placed into the snapshot.
    // This tests the new stationCount behavior.
    // ------------------------------------------------------------

    test.stationCount = 4;

    test.stations[0] = StationSnapshot {
        0,
        true,
        ItemType::Bun,
        ItemState::Raw,
        0
    };

    test.stations[1] = StationSnapshot {
        1,
        true,
        ItemType::Patty,
        ItemState::Cooking,
        2
    };

    test.stations[2] = StationSnapshot {
        2,
        true,
        ItemType::Lettuce,
        ItemState::Chopped,
        0
    };

    test.stations[3] = StationSnapshot {
        4,
        true,
        ItemType::Patty,
        ItemState::Cooked,
        1000
    };


    // ------------------------------------------------------------
    // Orders
    // ------------------------------------------------------------

    test.orderCount = 2;

    test.orders[0] = OrderSnapshot {
        0,
        RecipeType::Burger,
        30,
        false,
        false
    };

    test.orders[1] = OrderSnapshot {
        1,
        RecipeType::Salad,
        30,
        true,
        false
    };


    // ------------------------------------------------------------
    // Score
    // ------------------------------------------------------------

    test.score =
        int('s') +
        int('t') +
        int('i') +
        int('n') +
        int('k') +
        int('y');


    // ------------------------------------------------------------
    // Print original snapshot
    // ------------------------------------------------------------

    std::cout << "Test:" << std::endl;
    std::cout << to_string(test) << std::endl;


    // ------------------------------------------------------------
    // Convert and encode
    // ------------------------------------------------------------

    UDP_Snapshot protocolSnapshot =
        to_protocol(test);

    encode(
        w,
        protocolSnapshot
    );

    std::cout
        << "After encode, "
        << w.remaining()
        << " bytes remaining."
        << std::endl;


    // ------------------------------------------------------------
    // Print encoded buffer
    // ------------------------------------------------------------

    std::cout << "BUFFER" << std::endl;

    for (int i = 0; i < BUFFER_CAPACITY; i++)
    {
        std::cout
            << std::hex
            << std::setw(2)
            << std::setfill('0')
            << static_cast<int>(BUFFER[i])
            << " ";

        if (i % 8 == 7)
        {
            std::cout << std::endl;
        }
    }

    std::cout << std::dec << std::endl;


    // ------------------------------------------------------------
    // Decode
    // ------------------------------------------------------------

    UDP_Snapshot decodedProtocol{};

    decode(
        r,
        decodedProtocol
    );

    GameSnapshot testDecode =
        from_protocol(decodedProtocol);


    // ------------------------------------------------------------
    // Validation
    // ------------------------------------------------------------

    std::cout
        << "Player 1 facing preserved: "
        << (testDecode.players[0].facing ==
                    Direction::Left
                ? "PASS"
                : "FAIL")
        << std::endl;

    std::cout
        << "Player 2 facing preserved: "
        << (testDecode.players[1].facing ==
                    Direction::Right
                ? "PASS"
                : "FAIL")
        << std::endl;

    std::cout
        << "Player 1 action preserved: "
        << (testDecode.players[0].currentAction ==
                    PlayerAction::Chopping
                ? "PASS"
                : "FAIL")
        << std::endl;

    std::cout
        << "Player 2 action preserved: "
        << (testDecode.players[1].currentAction ==
                    PlayerAction::Cooking
                ? "PASS"
                : "FAIL")
        << std::endl;

    std::cout
        << "Station count preserved: "
        << (testDecode.stationCount == 4
                ? "PASS"
                : "FAIL")
        << std::endl;

    std::cout
        << "Order count preserved: "
        << (testDecode.orderCount == 2
                ? "PASS"
                : "FAIL")
        << std::endl;

    std::cout
        << "Player 1 held item preserved: "
        << (testDecode.players[0].heldItemType ==
                    ItemType::Tomato
                ? "PASS"
                : "FAIL")
        << std::endl;

    std::cout
        << "Player 2 held item preserved: "
        << (testDecode.players[1].heldItemType ==
                    ItemType::Plate
                ? "PASS"
                : "FAIL")
        << std::endl;


    // ------------------------------------------------------------
    // Print decoded snapshot
    // ------------------------------------------------------------

    std::cout << "DECODED TEST" << std::endl;
    std::cout << to_string(testDecode) << std::endl;

    return 0;
}