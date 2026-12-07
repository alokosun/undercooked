#include <cstdlib>
#include "GameState.h"

GameState::GameState()
    : players{
          Player(1, 1, 1),
          Player(2, 8, 6)
      },
      nextItemId(1),
      score(0),
      secondsUntilNextOrder(25)
{
    stations.emplace_back(1, StationType::IngredientStation, 2, 2);
    stations.emplace_back(2, StationType::ChoppingStation, 4, 2);
    stations.emplace_back(3, StationType::Stove, 6, 2);
    stations.emplace_back(4, StationType::PlateStation, 6, 4);
    stations.emplace_back(5, StationType::ServingStation, 7, 4);

    // Generic counters from the fixed map. These are real authoritative
    // storage stations so either player can drop/pick up ingredients here.
    stations.emplace_back(6, StationType::Counter, 3, 2);
    stations.emplace_back(7, StationType::Counter, 7, 2);
    stations.emplace_back(8, StationType::Counter, 2, 4);
    stations.emplace_back(9, StationType::Counter, 4, 4);

    // Start with one order, then introduce the second order later.
    // This gives the game an Overcooked-style order flow instead of
    // dumping every order on screen immediately.
    orders.emplace_back(1, RecipeType::Salad, 120);
}

Player* GameState::getPlayer(int playerId)
{
    for (int i = 0; i < MAX_PLAYERS; i++)
    {
        if (players[i].getId() == playerId)
        {
            return &players[i];
        }
    }

    return nullptr;
}

const Player* GameState::getPlayer(int playerId) const
{
    for (int i = 0; i < MAX_PLAYERS; i++)
    {
        if (players[i].getId() == playerId)
        {
            return &players[i];
        }
    }

    return nullptr;
}

Player& GameState::getPlayer1()
{
    return players[0];
}

Player& GameState::getPlayer2()
{
    return players[1];
}


const Map& GameState::getMap() const
{
    return kitchenMap;
}

bool GameState::movePlayer(int playerId, int dx, int dy)
{
    Player* player = getPlayer(playerId);

    if (player == nullptr)
    {
        return false;
    }

    int newX = player->getX() + dx;
    int newY = player->getY() + dy;

    if (!kitchenMap.isWalkable(newX, newY))
    {
        return false;
    }

    for (int i = 0; i < MAX_PLAYERS; i++)
    {
        if (players[i].getId() == playerId)
        {
            continue;
        }

        if (players[i].getX() == newX &&
            players[i].getY() == newY)
        {
            return false;
        }
    }

    if (dx > 0)
    {
        player->setFacing(Direction::Right);
    }
    else if (dx < 0)
    {
        player->setFacing(Direction::Left);
    }
    else if (dy > 0)
    {
        player->setFacing(Direction::Down);
    }
    else if (dy < 0)
    {
        player->setFacing(Direction::Up);
    }

    player->setPosition(newX, newY);

    return true;
}

Station* GameState::getStation(int stationId)
{
    for (Station& station : stations)
    {
        if (station.getId() == stationId)
        {
            return &station;
        }
    }

    return nullptr;
}

bool GameState::placeItemAtStation(Item* item, int stationId)
{
    Station* station = getStation(stationId);

    if (station == nullptr)
    {
        return false;
    }

    return station->placeItem(item);
}

Item* GameState::removeItemFromStation(int stationId)
{
    Station* station = getStation(stationId);

    if (station == nullptr)
    {
        return nullptr;
    }

    return station->removeItem();
}

bool GameState::chopAtStation(int playerId, int stationId)
{
    if (!isPlayerAdjacentToStation(playerId, stationId))
    {
        return false;
    }

    Station* station = getStation(stationId);

    if (station == nullptr)
    {
        return false;
    }

    return station->chopItem();
}

bool GameState::startCookingAtStation(int playerId, int stationId)
{
    if (!isPlayerAdjacentToStation(playerId, stationId))
    {
        return false;
    }

    Station* station = getStation(stationId);

    if (station == nullptr)
    {
        return false;
    }

    return station->startCooking();
}

bool GameState::finishCookingAtStation(int stationId)
{
    Station* station = getStation(stationId);

    if (station == nullptr)
    {
        return false;
    }

    return station->finishCooking();
}

bool GameState::isPlayerAdjacentToStation(int playerId, int stationId)
{
    Player* player = getPlayer(playerId);

    if (player == nullptr)
    {
        return false;
    }

    Station* station = getStation(stationId);

    if (station == nullptr)
    {
        return false;
    }

    int playerX = player->getX();
    int playerY = player->getY();

    int dx = std::abs(playerX - station->getX());
    int dy = std::abs(playerY - station->getY());

    return (dx + dy) == 1;
}

bool GameState::takeIngredient(
    int playerId,
    int stationId,
    ItemType type
)
{
    Player* player = getPlayer(playerId);

    if (player == nullptr)
    {
        return false;
    }

    if (player->isHoldingItem())
    {
        return false;
    }

    Station* station = getStation(stationId);

    if (station == nullptr)
    {
        return false;
    }

    if (station->getType() != StationType::IngredientStation)
    {
        return false;
    }

    if (!isPlayerAdjacentToStation(playerId, stationId))
    {
        return false;
    }

    if (type == ItemType::None ||
        type == ItemType::Plate)
    {
        return false;
    }

    auto newItem =
        std::make_unique<Item>(
            nextItemId++,
            type
        );

    Item* itemPtr =
        newItem.get();

    if (!player->pickUpItem(itemPtr))
    {
        return false;
    }

    items.push_back(
        std::move(newItem)
    );

    return true;
}

bool GameState::pickupFromStation(int playerId, int stationId)
{
    Player* player = getPlayer(playerId);

    if (player == nullptr)
    {
        return false;
    }

    if (!isPlayerAdjacentToStation(playerId, stationId))
    {
        return false;
    }

    if (player->isHoldingItem())
    {
        return false;
    }

    Station* station = getStation(stationId);

    if (station == nullptr || !station->isOccupied())
    {
        return false;
    }

    Item* item = station->removeItem();

    return player->pickUpItem(item);
}

bool GameState::dropAtStation(int playerId, int stationId)
{
    Player* player = getPlayer(playerId);

    if (player == nullptr)
    {
        return false;
    }

    if (!isPlayerAdjacentToStation(playerId, stationId))
    {
        return false;
    }

    if (!player->isHoldingItem())
    {
        return false;
    }

    Station* station = getStation(stationId);

    if (station == nullptr || station->isOccupied())
    {
        return false;
    }

    Item* item = player->dropItem();

    if (!station->placeItem(item))
    {
        player->pickUpItem(item);
        return false;
    }

    return true;
}

bool GameState::plateItem(int playerId, int stationId)
{

    Player* player = getPlayer(playerId);

    if (player == nullptr)
    {
        return false;
    }

    if (!isPlayerAdjacentToStation(playerId, stationId))
    {
        return false;
    }

    if (!player->isHoldingItem())
    {
        return false;
    }

    Station* station = getStation(stationId);

    if (station == nullptr || !station->isOccupied())
    {
        return false;
    }

    Item* plate = station->getItem();

    if (plate == nullptr || plate->getType() != ItemType::Plate)
    {
        return false;
    }

    Item* heldItem = player->getHeldItem();

    if (!plate->addToPlate(heldItem->getType(),heldItem->getState()))
    {
        return false;
    }

    player->dropItem();

    return true;
}

RecipeType GameState::checkPlateRecipe(int stationId)
{
    Station* station = getStation(stationId);

    if (station == nullptr || !station->isOccupied())
    {
        return RecipeType::None;
    }

    Item* item = station->getItem();

    if (item == nullptr || item->getType() != ItemType::Plate)
    {
        return RecipeType::None;
    }

    return item->getRecipeType();
}

int GameState::getScore() const
{
    return score;
}

bool GameState::serveOrder(int playerId, int stationId)
{
    if (!isPlayerAdjacentToStation(playerId, stationId))
    {
        return false;
    }

    Station* station = getStation(stationId);

    if (station == nullptr)
    {
        return false;
    }

    if (station->getType() != StationType::ServingStation)
    {
        return false;
    }

    if (!station->isOccupied())
    {
        return false;
    }

    Item* plate = station->getItem();

    if (plate == nullptr || plate->getType() != ItemType::Plate)
    {
        return false;
    }

    RecipeType recipe = plate->getRecipeType();

    if (recipe == RecipeType::None)
    {
        return false;
    }

    for (Order& order : orders)
    {
        if (!order.isCompleted() &&
            !order.isExpired() &&
            order.getRecipe() == recipe)
        {
            if (recipe == RecipeType::Salad)
            {
                score += 100;
            }
            else if (recipe == RecipeType::Burger)
            {
                score += 150;
            }

            order.complete();
            station->removeItem();

            return true;
        }
    }

    return false;
}

void GameState::addOrder(RecipeType recipe, int timeLimit)
{
    int newId = static_cast<int>(orders.size()) + 1;

    orders.emplace_back(newId, recipe, timeLimit);
}

void GameState::updateOrders(int seconds)
{
    for (Order& order : orders)
    {
        order.updateTimer(seconds);
    }

    if (orders.size() < MAX_ORDERS)
    {
        secondsUntilNextOrder -= seconds;

        if (secondsUntilNextOrder <= 0)
        {
            addOrder(
                RecipeType::Burger,
                150
            );

            // No more recipes are queued right now, but keeping
            // this positive avoids repeated attempts every tick.
            secondsUntilNextOrder = 9999;
        }
    }
}

const std::vector<Order>& GameState::getOrders() const
{
    return orders;
}

void GameState::updateCookingTimers(int seconds)
{
    for (Station& station : stations)
    {
        station.updateCookingTimer(seconds);
    }
}

bool GameState::handleAction(int playerId, ActionType action, int targetId)
{
    Player* player = getPlayer(playerId);

    if (player == nullptr)
    {
        return false;
    }

    bool success = false;

    switch (action)
    {
        case ActionType::MoveUp:
            success = movePlayer(playerId, 0, -1);
            break;

        case ActionType::MoveDown:
            success = movePlayer(playerId, 0, 1);
            break;

        case ActionType::MoveLeft:
            success = movePlayer(playerId, -1, 0);
            break;

        case ActionType::MoveRight:
            success = movePlayer(playerId, 1, 0);
            break;

        case ActionType::Pickup:
            success = pickupFromStation(playerId, targetId);
            break;

        case ActionType::Drop:
            success = dropAtStation(playerId, targetId);
            break;

        case ActionType::Chop:
            success = chopAtStation(playerId, targetId);
            break;

        case ActionType::Cook:
            success = startCookingAtStation(playerId, targetId);
            break;

        case ActionType::Plate:
            success = plateItem(playerId, targetId);
            break;

        case ActionType::Serve:
            success = serveOrder(playerId, targetId);
            break;

        default:
            return false;
    }

    if (!success)
    {
        return false;
    }

    switch (action)
    {
        case ActionType::Pickup:
            player->startAction(PlayerAction::PickingUp, 0.25f);
            break;

        case ActionType::Drop:
            player->startAction(PlayerAction::Dropping, 0.25f);
            break;

        case ActionType::Chop:
            player->startAction(PlayerAction::Chopping, 0.5f);
            break;

        case ActionType::Cook:
            player->startAction(PlayerAction::Cooking, 0.5f);
            break;

        case ActionType::Plate:
            player->startAction(PlayerAction::Plating, 0.35f);
            break;

        case ActionType::Serve:
            player->startAction(PlayerAction::Serving, 0.5f);
            break;

        default:
            player->setCurrentAction(PlayerAction::Idle);
            break;
    }

    return true;
}

GameSnapshot GameState::getSnapshot() const
{
    GameSnapshot snapshot{};

    // ========================================================
    // Players
    // ========================================================

    snapshot.playerCount = 0;

    for (int i = 0; i < MAX_PLAYERS; i++)
    {
        const Player& player = players[i];

        snapshot.players[i].playerId =
            player.getId();

        snapshot.players[i].x =
            player.getX();

        snapshot.players[i].y =
            player.getY();

        snapshot.players[i].heldItemType =
            ItemType::None;
        snapshot.players[i].heldItemState =
            ItemState::Raw;

        if (player.isHoldingItem())
        {
            snapshot.players[i].heldItemType =
                player.getHeldItem()->getType();
            snapshot.players[i].heldItemState =
                player.getHeldItem()->getState();
        }

        snapshot.players[i].facing =
            player.getFacing();

        snapshot.players[i].currentAction =
            player.getCurrentAction();

        snapshot.players[i].actionTimeRemaining =
            player.getActionTimeRemaining();

        snapshot.playerCount++;
    }

    // ========================================================
    // Stations
    // ========================================================

    snapshot.stationCount = 0;

    for (const Station& station : stations)
    {
        if (!station.isOccupied())
        {
            continue;
        }

        if (snapshot.stationCount >= MAX_STATIONS)
        {
            break;
        }

        int i = snapshot.stationCount;

        snapshot.stations[i].stationId =
            station.getId();

        snapshot.stations[i].occupied =
            true;

        snapshot.stations[i].cookingTimeRemaining =
            station.getCookingTimeRemaining();

        Item* item =
            station.getItem();

        if (item != nullptr)
        {
            snapshot.stations[i].itemType =
                item->getType();

            snapshot.stations[i].itemState =
                item->getState();
        }

        snapshot.stationCount++;
    }

    // ========================================================
    // Orders
    // ========================================================

    snapshot.orderCount =
        static_cast<int>(
            orders.size()
        );

    if (snapshot.orderCount >
        MAX_ORDERS)
    {
        snapshot.orderCount =
            MAX_ORDERS;
    }

    for (int i = 0;
         i < snapshot.orderCount;
         i++)
    {
        snapshot.orders[i].orderId =
            orders[i].getId();

        snapshot.orders[i].recipe =
            orders[i].getRecipe();

        snapshot.orders[i].timeRemaining =
            orders[i].getTimeRemaining();

        snapshot.orders[i].completed =
            orders[i].isCompleted();

        snapshot.orders[i].expired =
            orders[i].isExpired();
    }

    snapshot.score = score;

    return snapshot;
}

void GameState::updatePlayerActions(float deltaTime)
{
    for (int i = 0; i < MAX_PLAYERS; i++)
    {
        players[i].updateAction(deltaTime);
    }
}