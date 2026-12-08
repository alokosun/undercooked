#include "Player.h"

Player::Player(int playerId, int startX, int startY)
    : id(playerId),
      x(startX),
      y(startY),
      heldItem(nullptr),
      facing(Direction::Down),
      currentAction(PlayerAction::Idle),
      actionTimeRemaining(0.0f)
{
}

int Player::getId() const
{
    return id;
}

int Player::getX() const
{
    return x;
}

int Player::getY() const
{
    return y;
}

void Player::setPosition(int newX, int newY)
{
    x = newX;
    y = newY;
}

void Player::move(float dx, float dy)
{
    x += dx;
    y += dy;
}

bool Player::isHoldingItem() const
{
    return heldItem != nullptr;
}

Item* Player::getHeldItem() const
{
    return heldItem;
}

bool Player::pickUpItem(Item* item)
{
    if (heldItem != nullptr || item == nullptr)
    {
        return false;
    }

    heldItem = item;
    return true;
}

Item* Player::dropItem()
{
    Item* item = heldItem;
    heldItem = nullptr;

    return item;
}

Direction Player::getFacing() const
{
    return facing;
}

void Player::setFacing(Direction direction)
{
    facing = direction;
}

PlayerAction Player::getCurrentAction() const
{
    return currentAction;
}

void Player::setCurrentAction(PlayerAction action)
{
    currentAction = action;
}

void Player::startAction(PlayerAction action, float duration)
{
    currentAction = action;
    actionTimeRemaining = duration;
}

void Player::updateAction(float deltaTime)
{
    if (currentAction == PlayerAction::Idle)
    {
        return;
    }

    actionTimeRemaining -= deltaTime;

    if (actionTimeRemaining <= 0.0f)
    {
        actionTimeRemaining = 0.0f;
        currentAction = PlayerAction::Idle;
    }
}
float Player::getActionTimeRemaining() const
{
    return actionTimeRemaining;
}
