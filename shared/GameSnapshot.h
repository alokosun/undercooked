//Author: Alyssa
//Struct definitions of Snapshots to be used by backend

#ifndef GAMESNAPSHOT_H
#define GAMESNAPSHOT_H

#include "Player.h"
#include "Settings.h"

struct PlayerSnapshot
{
    int playerId;
    float x;
    float y;
    ItemType heldItemType = ItemType::None;
    ItemState heldItemState = ItemState::Raw;
    uint8_t heldPlateContents = 0;

    Direction facing = Direction::Down;
    PlayerAction currentAction = PlayerAction::Idle;
    float actionTimeRemaining = 0.0f;
};

struct StationSnapshot
{
    int stationId;
    bool occupied;
    ItemType itemType;
    ItemState itemState;
    uint8_t plateContents = 0;
    int cookingTimeRemaining;
};

struct OrderSnapshot
{
    int orderId;
    RecipeType recipe;
    int timeRemaining;
    bool completed;
    bool expired;
};

struct GameSnapshot
{
    PlayerSnapshot players[MAX_PLAYERS];
    int playerCount = 0;

    StationSnapshot stations[MAX_STATIONS];
    int stationCount = 0;

    OrderSnapshot orders[MAX_ORDERS];
    int orderCount = 0;

    int score;
};

#endif