#ifndef STATION_H
#define STATION_H

#include "Item.h"

enum class StationType
{
    IngredientStation,
    ChoppingStation,
    Stove,
    PlateStation,
    ServingStation,
    Counter
};

class Station
{
private:
    int id;
    StationType type;
    int x;
    int y;
    Item* currentItem;
    int cookingTimeRemaining;
    int cookingDuration;
    ItemType ingredientType;

public:
    Station(int stationId, StationType stationType, int xPos, int yPos,
            ItemType ingredient = ItemType::None);

    int getId() const;
    StationType getType() const;
    int getX() const;
    int getY() const;
    ItemType getIngredientType() const;

    bool isOccupied() const;

    Item* getItem() const;

    bool placeItem(Item* item);
    Item* removeItem();

    bool chopItem();
    bool startCooking();
    bool finishCooking();

    void updateCookingTimer(int seconds);
    int getCookingTimeRemaining() const;
    bool isCooking() const;
};

#endif