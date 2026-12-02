#include <iostream>
#include <string>

#include "GameState.h"
#include "Item.h"
#include "Player.h"


void check(
    bool condition,
    const std::string& description,
    int& passed,
    int& failed
)
{
    if (condition)
    {
        std::cout
            << description
            << ": PASS"
            << std::endl;

        passed++;
    }
    else
    {
        std::cout
            << description
            << ": FAIL"
            << std::endl;

        failed++;
    }
}


// ============================================================
// SALAD TEST
//
// Lettuce + Tomato
//      ↓
// Chop both
//      ↓
// Plate
//      ↓
// Serve
//      ↓
// 100 points
// ============================================================

void testSalad(int& passed, int& failed)
{
    std::cout
        << "\n==============================\n"
        << "SALAD GAMEPLAY TEST\n"
        << "==============================\n";

    GameState game;

    Player& player =
        game.getPlayer1();


    Item lettuce(
        100,
        ItemType::Lettuce
    );

    Item tomato(
        101,
        ItemType::Tomato
    );

    Item plate(
        102,
        ItemType::Plate
    );


    // --------------------------------------------------------
    // Put plate at plate station.
    // Station 4 = Plate Station
    // --------------------------------------------------------

    check(
        game.placeItemAtStation(
            &plate,
            4
        ),
        "Place empty plate at plate station",
        passed,
        failed
    );


    // ========================================================
    // LETTUCE
    // ========================================================

    check(
        game.placeItemAtStation(
            &lettuce,
            1
        ),
        "Place lettuce at ingredient station",
        passed,
        failed
    );


    // Ingredient station = (2,2)
    // Player stands at (2,1).
    player.setPosition(
        2.0f,
        1.0f
    );


    check(
        game.handleAction(
            1,
            ActionType::Pickup,
            1
        ),
        "Pick up lettuce",
        passed,
        failed
    );


    check(
        player.getHeldItem() == &lettuce,
        "Player is holding lettuce",
        passed,
        failed
    );


    // Chopping station = (4,2)
    // Player stands at (4,1).
    player.setPosition(
        4.0f,
        1.0f
    );


    check(
        game.handleAction(
            1,
            ActionType::Drop,
            2
        ),
        "Place lettuce on chopping station",
        passed,
        failed
    );


    check(
        game.handleAction(
            1,
            ActionType::Chop,
            2
        ),
        "Chop lettuce",
        passed,
        failed
    );


    check(
        lettuce.getState() ==
            ItemState::Chopped,
        "Lettuce state is Chopped",
        passed,
        failed
    );


    check(
        game.handleAction(
            1,
            ActionType::Pickup,
            2
        ),
        "Pick up chopped lettuce",
        passed,
        failed
    );


    // Plate station = (6,4)
    // Player stands at (6,3).
    player.setPosition(
        6.0f,
        3.0f
    );


    check(
        game.handleAction(
            1,
            ActionType::Plate,
            4
        ),
        "Add chopped lettuce to plate",
        passed,
        failed
    );


    check(
        !player.isHoldingItem(),
        "Player no longer holds lettuce",
        passed,
        failed
    );


    // ========================================================
    // TOMATO
    // ========================================================

    check(
        game.placeItemAtStation(
            &tomato,
            1
        ),
        "Place tomato at ingredient station",
        passed,
        failed
    );


    player.setPosition(
        2.0f,
        1.0f
    );


    check(
        game.handleAction(
            1,
            ActionType::Pickup,
            1
        ),
        "Pick up tomato",
        passed,
        failed
    );


    player.setPosition(
        4.0f,
        1.0f
    );


    check(
        game.handleAction(
            1,
            ActionType::Drop,
            2
        ),
        "Place tomato on chopping station",
        passed,
        failed
    );


    check(
        game.handleAction(
            1,
            ActionType::Chop,
            2
        ),
        "Chop tomato",
        passed,
        failed
    );


    check(
        tomato.getState() ==
            ItemState::Chopped,
        "Tomato state is Chopped",
        passed,
        failed
    );


    check(
        game.handleAction(
            1,
            ActionType::Pickup,
            2
        ),
        "Pick up chopped tomato",
        passed,
        failed
    );


    player.setPosition(
        6.0f,
        3.0f
    );


    check(
        game.handleAction(
            1,
            ActionType::Plate,
            4
        ),
        "Add chopped tomato to plate",
        passed,
        failed
    );


    // ========================================================
    // CHECK RECIPE
    // ========================================================

    check(
        game.checkPlateRecipe(4) ==
            RecipeType::Salad,
        "Plate recognized as Salad",
        passed,
        failed
    );


    // ========================================================
    // MOVE PLATE TO SERVING STATION
    // ========================================================

    check(
        game.handleAction(
            1,
            ActionType::Pickup,
            4
        ),
        "Pick up completed salad plate",
        passed,
        failed
    );


    // Serving station = (7,4)
    // Player stands at (7,3).
    player.setPosition(
        7.0f,
        3.0f
    );


    check(
        game.handleAction(
            1,
            ActionType::Drop,
            5
        ),
        "Place salad at serving station",
        passed,
        failed
    );


    check(
        game.handleAction(
            1,
            ActionType::Serve,
            5
        ),
        "Serve salad order",
        passed,
        failed
    );


    check(
        game.getScore() == 100,
        "Salad gives 100 points",
        passed,
        failed
    );


    check(
        !game.getStation(5)->isOccupied(),
        "Serving station empty after serving",
        passed,
        failed
    );
}


// ============================================================
// BURGER TEST
//
// Patty
//   ↓
// Chop
//   ↓
// Cook
//
// Bun + Cooked Patty
//       ↓
//      Plate
//       ↓
//      Serve
//       ↓
//    150 points
// ============================================================

void testBurger(int& passed, int& failed)
{
    std::cout
        << "\n==============================\n"
        << "BURGER GAMEPLAY TEST\n"
        << "==============================\n";

    GameState game;

    Player& player =
        game.getPlayer1();


    Item patty(
        200,
        ItemType::Patty
    );

    Item bun(
        201,
        ItemType::Bun
    );

    Item plate(
        202,
        ItemType::Plate
    );


    check(
        game.placeItemAtStation(
            &plate,
            4
        ),
        "Place empty plate at plate station",
        passed,
        failed
    );


    // ========================================================
    // PATTY
    // ========================================================

    check(
        game.placeItemAtStation(
            &patty,
            1
        ),
        "Place patty at ingredient station",
        passed,
        failed
    );


    player.setPosition(
        2.0f,
        1.0f
    );


    check(
        game.handleAction(
            1,
            ActionType::Pickup,
            1
        ),
        "Pick up patty",
        passed,
        failed
    );


    player.setPosition(
        4.0f,
        1.0f
    );


    check(
        game.handleAction(
            1,
            ActionType::Drop,
            2
        ),
        "Place patty on chopping station",
        passed,
        failed
    );


    check(
        game.handleAction(
            1,
            ActionType::Chop,
            2
        ),
        "Chop patty",
        passed,
        failed
    );


    check(
        patty.getState() ==
            ItemState::Chopped,
        "Patty state is Chopped",
        passed,
        failed
    );


    check(
        game.handleAction(
            1,
            ActionType::Pickup,
            2
        ),
        "Pick up chopped patty",
        passed,
        failed
    );


    // ========================================================
    // STOVE
    // ========================================================

    // Stove = (6,2)
    // Player stands at (6,1).
    player.setPosition(
        6.0f,
        1.0f
    );


    check(
        game.handleAction(
            1,
            ActionType::Drop,
            3
        ),
        "Place patty on stove",
        passed,
        failed
    );


    check(
        game.handleAction(
            1,
            ActionType::Cook,
            3
        ),
        "Start cooking patty",
        passed,
        failed
    );


    check(
        patty.getState() ==
            ItemState::Cooking,
        "Patty state is Cooking",
        passed,
        failed
    );


    // Finish the cooking operation.
    check(
        game.finishCookingAtStation(3),
        "Finish cooking patty",
        passed,
        failed
    );


    check(
        patty.getState() ==
            ItemState::Cooked,
        "Patty state is Cooked",
        passed,
        failed
    );


    check(
        game.handleAction(
            1,
            ActionType::Pickup,
            3
        ),
        "Pick up cooked patty",
        passed,
        failed
    );


    // ========================================================
    // ADD PATTY TO PLATE
    // ========================================================

    player.setPosition(
        6.0f,
        3.0f
    );


    check(
        game.handleAction(
            1,
            ActionType::Plate,
            4
        ),
        "Add cooked patty to plate",
        passed,
        failed
    );


    // ========================================================
    // BUN
    // ========================================================

    check(
        game.placeItemAtStation(
            &bun,
            1
        ),
        "Place bun at ingredient station",
        passed,
        failed
    );


    player.setPosition(
        2.0f,
        1.0f
    );


    check(
        game.handleAction(
            1,
            ActionType::Pickup,
            1
        ),
        "Pick up bun",
        passed,
        failed
    );


    player.setPosition(
        6.0f,
        3.0f
    );


    check(
        game.handleAction(
            1,
            ActionType::Plate,
            4
        ),
        "Add bun to plate",
        passed,
        failed
    );


    // ========================================================
    // CHECK BURGER
    // ========================================================

    check(
        game.checkPlateRecipe(4) ==
            RecipeType::Burger,
        "Plate recognized as Burger",
        passed,
        failed
    );


    // ========================================================
    // SERVE BURGER
    // ========================================================

    check(
        game.handleAction(
            1,
            ActionType::Pickup,
            4
        ),
        "Pick up completed burger plate",
        passed,
        failed
    );


    player.setPosition(
        7.0f,
        3.0f
    );


    check(
        game.handleAction(
            1,
            ActionType::Drop,
            5
        ),
        "Place burger at serving station",
        passed,
        failed
    );


    check(
        game.handleAction(
            1,
            ActionType::Serve,
            5
        ),
        "Serve burger order",
        passed,
        failed
    );


    check(
        game.getScore() == 150,
        "Burger gives 150 points",
        passed,
        failed
    );


    check(
        !game.getStation(5)->isOccupied(),
        "Serving station empty after burger served",
        passed,
        failed
    );
}

void testIngredientStation(int& passed, int& failed)
{
    std::cout
        << "\n==============================\n"
        << "INGREDIENT STATION TEST\n"
        << "==============================\n";

    GameState game;
    Player& player = game.getPlayer1();

    // Ingredient station is at (2,2),
    // so stand at (2,1).
    player.setPosition(2.0f, 1.0f);

    check(
        game.takeIngredient(
            1,
            1,
            ItemType::Lettuce
        ),
        "Take lettuce from ingredient station",
        passed,
        failed
    );

    check(
        player.isHoldingItem(),
        "Player is holding spawned ingredient",
        passed,
        failed
    );

    check(
        player.getHeldItem()->getType() ==
            ItemType::Lettuce,
        "Spawned ingredient is lettuce",
        passed,
        failed
    );

    check(
        !game.takeIngredient(
            1,
            1,
            ItemType::Tomato
        ),
        "Cannot take another ingredient while holding one",
        passed,
        failed
    );

    player.dropItem();

    check(
        game.takeIngredient(
            1,
            1,
            ItemType::Tomato
        ),
        "Take tomato from ingredient station",
        passed,
        failed
    );

    check(
        player.getHeldItem()->getType() ==
            ItemType::Tomato,
        "Spawned ingredient is tomato",
        passed,
        failed
    );

    player.dropItem();

    check(
        game.takeIngredient(
            1,
            1,
            ItemType::Bun
        ),
        "Take bun from ingredient station",
        passed,
        failed
    );

    player.dropItem();

    check(
        game.takeIngredient(
            1,
            1,
            ItemType::Patty
        ),
        "Take patty from ingredient station",
        passed,
        failed
    );

    player.dropItem();

    check(
        !game.takeIngredient(
            1,
            1,
            ItemType::Plate
        ),
        "Ingredient station rejects plate",
        passed,
        failed
    );
}

// ============================================================
// MAIN
// ============================================================

int main()
{
    int passed = 0;
    int failed = 0;

    testIngredientStation(
        passed,
        failed
    );

    testSalad(
        passed,
        failed
    );


    testBurger(
        passed,
        failed
    );


    std::cout
        << "\n==============================\n"
        << "FINAL RESULT\n"
        << "==============================\n";

    std::cout
        << "Passed: "
        << passed
        << std::endl;

    std::cout
        << "Failed: "
        << failed
        << std::endl;


    if (failed == 0)
    {
        std::cout
            << "\nALL GAMEPLAY TESTS PASSED"
            << std::endl;

        return 0;
    }


    std::cout
        << "\nSOME GAMEPLAY TESTS FAILED"
        << std::endl;

    return 1;
}
