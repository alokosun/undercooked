#ifndef PLAYER_H
#define PLAYER_H

#include "Item.h"

enum class Direction
{
    Up,
    Down,
    Left,
    Right
};

enum class PlayerAction
{
    Idle,
    PickingUp,
    Dropping,
    Chopping,
    Cooking,
    Plating,
    Serving
};

class Player
{
private:
    int id;
    int x;
    int y;

    Item* heldItem;

    Direction facing;
    PlayerAction currentAction;
    float actionTimeRemaining;

public:

    Player(int playerId, int startX, int startY);

    int getId() const;

    int getX() const;
    int getY() const;

    void setPosition(int newX, int newY);

    void move(float dx, float dy);

    bool isHoldingItem() const;
    Item* getHeldItem() const;

    bool pickUpItem(Item* item);
    Item* dropItem();

    Direction getFacing() const;
    void setFacing(Direction direction);

    PlayerAction getCurrentAction() const;
    void setCurrentAction(PlayerAction action);

    void startAction(PlayerAction action, float duration);
    void updateAction(float deltaTime);
    float getActionTimeRemaining() const;
};

#endif