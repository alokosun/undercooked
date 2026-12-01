#include <SFML/Graphics.hpp>

#include <iostream>

#include "GameRenderer.h"
#include "GameState.h"
#include "Item.h"
#include "Station.h"


// ============================================================
// Finds which station the player is standing next to.
// Returns station ID, or -1 if none.
// ============================================================

int findAdjacentStation(GameState& game, int playerId)
{
    for (int stationId = 1; stationId <= MAX_STATIONS; stationId++)
    {
        if (game.isPlayerAdjacentToStation(playerId, stationId))
        {
            return stationId;
        }
    }

    return -1;
}


// ============================================================
// Perform contextual interaction using E.
//
// Behavior depends on station type and current player state.
// ============================================================

bool interact(GameState& game, int playerId)
{
    int stationId =
        findAdjacentStation(game, playerId);

    if (stationId == -1)
    {
        std::cout
            << "No station nearby."
            << std::endl;

        return false;
    }


    Station* station =
        game.getStation(stationId);

    if (station == nullptr)
    {
        return false;
    }


    Player& player =
        game.getPlayer1();


    std::cout
        << "Interacting with station "
        << stationId
        << std::endl;


    // ========================================================
    // CHOPPING STATION
    // ========================================================

    if (station->getType() ==
        StationType::ChoppingStation)
    {
        // If item is already on chopping station,
        // chop it first.
        if (station->isOccupied() &&
            !player.isHoldingItem())
        {
            if (game.handleAction(
                    playerId,
                    ActionType::Chop,
                    stationId))
            {
                std::cout
                    << "Chopped item."
                    << std::endl;

                return true;
            }

            // If it cannot be chopped anymore,
            // pick it back up.
            if (game.handleAction(
                    playerId,
                    ActionType::Pickup,
                    stationId))
            {
                std::cout
                    << "Picked up item from chopping station."
                    << std::endl;

                return true;
            }
        }


        // Holding something + empty station = drop it.
        if (player.isHoldingItem() &&
            !station->isOccupied())
        {
            if (game.handleAction(
                    playerId,
                    ActionType::Drop,
                    stationId))
            {
                std::cout
                    << "Placed item on chopping station."
                    << std::endl;

                return true;
            }
        }
    }


    // ========================================================
    // STOVE
    // ========================================================

    if (station->getType() ==
        StationType::Stove)
    {
        if (station->isOccupied() &&
            !player.isHoldingItem())
        {
            // Try starting cooking.
            if (game.handleAction(
                    playerId,
                    ActionType::Cook,
                    stationId))
            {
                std::cout
                    << "Started cooking."
                    << std::endl;

                return true;
            }

            // If cooking isn't possible, try pickup.
            if (game.handleAction(
                    playerId,
                    ActionType::Pickup,
                    stationId))
            {
                std::cout
                    << "Picked up item from stove."
                    << std::endl;

                return true;
            }
        }


        if (player.isHoldingItem() &&
            !station->isOccupied())
        {
            if (game.handleAction(
                    playerId,
                    ActionType::Drop,
                    stationId))
            {
                std::cout
                    << "Placed item on stove."
                    << std::endl;

                return true;
            }
        }
    }


    // ========================================================
    // PLATE STATION
    // ========================================================

    if (station->getType() ==
        StationType::PlateStation)
    {
        // Holding ingredient + plate is present.
        if (player.isHoldingItem() &&
            station->isOccupied())
        {
            if (game.handleAction(
                    playerId,
                    ActionType::Plate,
                    stationId))
            {
                std::cout
                    << "Added ingredient to plate."
                    << std::endl;

                return true;
            }
        }


        // Not holding anything -> pick up plate.
        if (!player.isHoldingItem() &&
            station->isOccupied())
        {
            if (game.handleAction(
                    playerId,
                    ActionType::Pickup,
                    stationId))
            {
                std::cout
                    << "Picked up plate."
                    << std::endl;

                return true;
            }
        }


        // Empty station and holding something.
        if (player.isHoldingItem() &&
            !station->isOccupied())
        {
            if (game.handleAction(
                    playerId,
                    ActionType::Drop,
                    stationId))
            {
                std::cout
                    << "Placed item at plate station."
                    << std::endl;

                return true;
            }
        }
    }


    // ========================================================
    // SERVING STATION
    // ========================================================

    if (station->getType() ==
        StationType::ServingStation)
    {
        if (game.handleAction(
                playerId,
                ActionType::Serve,
                stationId))
        {
            std::cout
                << "Order served!"
                << std::endl;

            return true;
        }


        if (player.isHoldingItem() &&
            !station->isOccupied())
        {
            if (game.handleAction(
                    playerId,
                    ActionType::Drop,
                    stationId))
            {
                std::cout
                    << "Placed item at serving station."
                    << std::endl;

                return true;
            }
        }
    }


    // ========================================================
    // INGREDIENT STATION
    // ========================================================

    if (station->getType() ==
        StationType::IngredientStation)
    {
        if (!player.isHoldingItem() &&
            station->isOccupied())
        {
            if (game.handleAction(
                    playerId,
                    ActionType::Pickup,
                    stationId))
            {
                std::cout
                    << "Picked up ingredient."
                    << std::endl;

                return true;
            }
        }


        if (player.isHoldingItem() &&
            !station->isOccupied())
        {
            if (game.handleAction(
                    playerId,
                    ActionType::Drop,
                    stationId))
            {
                std::cout
                    << "Placed item at ingredient station."
                    << std::endl;

                return true;
            }
        }
    }


    std::cout
        << "Nothing happened."
        << std::endl;

    return false;
}


// ============================================================
// MAIN
// ============================================================

int main()
{
    constexpr int TILE_SIZE = 64;

    constexpr int WINDOW_WIDTH =
        10 * TILE_SIZE;

    constexpr int WINDOW_HEIGHT =
        8 * TILE_SIZE;


    sf::RenderWindow window(
        sf::VideoMode(
            WINDOW_WIDTH,
            WINDOW_HEIGHT
        ),
        "Undercooked"
    );

    window.setFramerateLimit(60);


    // ========================================================
    // REAL LOCAL GAME STATE
    // ========================================================

    GameState game;


    // ========================================================
    // TEMPORARY ITEMS FOR LOCAL CLIENT TESTING
    //
    // These stay alive for the entire program, so the Station
    // Item* pointers remain valid.
    // ========================================================

    Item tomato(
        1,
        ItemType::Tomato
    );

    Item plate(
        2,
        ItemType::Plate
    );


    // Ingredient station = station 1
    game.placeItemAtStation(
        &tomato,
        1
    );


    // Plate station = station 4
    game.placeItemAtStation(
        &plate,
        4
    );


    GameRenderer renderer;


    sf::Clock frameClock;
    sf::Clock secondClock;


    // ========================================================
    // MAIN LOOP
    // ========================================================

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


            if (event.type ==
                sf::Event::KeyPressed)
            {
                switch (event.key.code)
                {
                    // ----------------------------------------
                    // Movement
                    // ----------------------------------------

                    case sf::Keyboard::W:
                    case sf::Keyboard::Up:

                        game.handleAction(
                            1,
                            ActionType::MoveUp
                        );

                        break;


                    case sf::Keyboard::S:
                    case sf::Keyboard::Down:

                        game.handleAction(
                            1,
                            ActionType::MoveDown
                        );

                        break;


                    case sf::Keyboard::A:
                    case sf::Keyboard::Left:

                        game.handleAction(
                            1,
                            ActionType::MoveLeft
                        );

                        break;


                    case sf::Keyboard::D:
                    case sf::Keyboard::Right:

                        game.handleAction(
                            1,
                            ActionType::MoveRight
                        );

                        break;


                    // ----------------------------------------
                    // Interaction
                    // ----------------------------------------

                    case sf::Keyboard::E:

                        interact(
                            game,
                            1
                        );

                        break;


                    case sf::Keyboard::Escape:

                        window.close();

                        break;


                    default:
                        break;
                }
            }
        }


        // ====================================================
        // Update timers
        // ====================================================

        game.updatePlayerActions(
            deltaTime
        );


        if (secondClock.getElapsedTime().asSeconds()
            >= 1.0f)
        {
            game.updateCookingTimers(1);
            game.updateOrders(1);

            secondClock.restart();
        }


        // ====================================================
        // Get authoritative game snapshot
        // ====================================================

        GameSnapshot snapshot =
            game.getSnapshot();


        // ====================================================
        // Renderer interpolation
        // ====================================================

        renderer.update(
            snapshot,
            deltaTime
        );


        // ====================================================
        // Draw
        // ====================================================

        window.clear(
            sf::Color(35, 38, 42)
        );


        renderer.render(
            window,
            snapshot
        );


        window.display();
    }


    return 0;
}