//Author: Grace
//Encode and decode single game snapshot - uses 71 bytes atm.

#include <iostream>
#include <iomanip>

#include "packetmaker.h"
#include "protocol.h"
#include "serialization.h"
#include "api.h"
#include "GameState.h"
#include "Item.h"
#include "string_helpers.cpp"

short BUFFER_CAPACITY = 80;

int main()
{
    // ------------------------------------------------
    // PLAYER ACTION TIMER TEST
    // ------------------------------------------------

    std::cout << "=== Player Action Timer Test ===" << std::endl;

    Player timerTestPlayer(99, 0, 0);

    timerTestPlayer.startAction(
        PlayerAction::Chopping,
        0.5f
    );

    std::cout << "Action starts as chopping: "
              << (timerTestPlayer.getCurrentAction() == PlayerAction::Chopping
                      ? "PASS"
                      : "FAIL")
              << std::endl;

    timerTestPlayer.updateAction(0.25f);

    std::cout << "Action still active after 0.25 sec: "
              << (timerTestPlayer.getCurrentAction() == PlayerAction::Chopping
                      ? "PASS"
                      : "FAIL")
              << std::endl;

    timerTestPlayer.updateAction(0.25f);

    std::cout << "Action returns to idle after 0.5 sec: "
              << (timerTestPlayer.getCurrentAction() == PlayerAction::Idle
                      ? "PASS"
                      : "FAIL")
              << std::endl;

    std::cout << std::endl;


    // ------------------------------------------------
    // GAME SNAPSHOT PACKET TEST
    // ------------------------------------------------

    std::cout << "=== Game Snapshot Packet Test ===" << std::endl;

    std::cout << "Buffer Capacity: "
              << BUFFER_CAPACITY
              << std::endl;

    uint8_t BUFFER[BUFFER_CAPACITY]{};

    Buffer_Writer w =
        Buffer_Writer(BUFFER, BUFFER_CAPACITY);

    Buffer_Reader r =
        Buffer_Reader(BUFFER, BUFFER_CAPACITY);

    GameSnapshot test{};

    std::cout
        << "Player Test: sending player 67 with position (-67, -67) holding a tomato"
        << std::endl;

    test.player1 = PlayerSnapshot {
        67,
        -67,
        -67,
        true,
        ItemType::Tomato,
        Direction::Left,
        PlayerAction::Chopping
    };

    test.player2 = PlayerSnapshot {
        1,
        69,
        69,
        true,
        ItemType::Plate,
        Direction::Right,
        PlayerAction::Cooking
    };

    test.stations[0] =
        StationSnapshot {
            0,
            true,
            ItemType::Bun,
            ItemState::Raw,
            0
        };

    test.stations[1] =
        StationSnapshot {
            1,
            true,
            ItemType::Patty,
            ItemState::Cooking,
            2
        };

    test.stations[2] =
        StationSnapshot {
            2,
            true,
            ItemType::Lettuce,
            ItemState::Chopped,
            0
        };

    test.stations[3] =
        StationSnapshot {
            3,
            false
        };

    test.stations[4] =
        StationSnapshot {
            4,
            true,
            ItemType::Patty,
            ItemState::Cooked,
            1000
        };

    test.orders[0] =
        OrderSnapshot {
            0,
            RecipeType::Burger,
            30,
            false,
            false
        };

    test.orders[1] =
        OrderSnapshot {
            1,
            RecipeType::Salad,
            30,
            true,
            false
        };

    test.score =
        int('s') +
        int('t') +
        int('i') +
        int('n') +
        int('k') +
        int('y');

    std::cout << "Test:"
              << std::endl
              << to_string(test)
              << std::endl;

    encode(
        w,
        to_protocol(test)
    );

    std::cout << "After encode, "
              << std::to_string(w.remaining())
              << " bytes remaining."
              << std::endl;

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

    UDP_Snapshot api_fail;

    decode(
        r,
        api_fail
    );

    GameSnapshot test_decode =
        from_protocol(api_fail);

    std::cout << "Player 1 facing preserved: "
              << (test_decode.player1.facing == Direction::Left
                      ? "PASS"
                      : "FAIL")
              << std::endl;

    std::cout << "Player 2 facing preserved: "
              << (test_decode.player2.facing == Direction::Right
                      ? "PASS"
                      : "FAIL")
              << std::endl;

    std::cout << "Player 1 action preserved: "
              << (test_decode.player1.currentAction == PlayerAction::Chopping
                      ? "PASS"
                      : "FAIL")
              << std::endl;

    std::cout << "Player 2 action preserved: "
              << (test_decode.player2.currentAction == PlayerAction::Cooking
                      ? "PASS"
                      : "FAIL")
              << std::endl;

    std::cout << "DECODED TEST"
              << std::endl
              << to_string(test_decode)
              << std::endl;

    return 0;
}

void clear_buffer(uint8_t* b, size_t capacity)
{
    for (size_t i = 0; i < capacity; i++)
    {
        b[i] = 0;
    }
}