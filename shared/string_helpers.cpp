#include "string_helpers.h"

std::string to_string(ItemType i)
{
    switch (i)
    {
        case ItemType::None:
            return "None";

        case ItemType::Lettuce:
            return "Lettuce";

        case ItemType::Tomato:
            return "Tomato";

        case ItemType::Bun:
            return "Bun";

        case ItemType::Patty:
            return "Patty";

        case ItemType::Plate:
            return "Plate";
    }

    return "Unknown";
}


std::string to_string(ItemState i)
{
    switch (i)
    {
        case ItemState::Raw:
            return "Raw";

        case ItemState::Chopped:
            return "Chopped";

        case ItemState::Cooking:
            return "Cooking";

        case ItemState::Cooked:
            return "Cooked";
    }

    return "Unknown";
}


std::string to_string(RecipeType r)
{
    switch (r)
    {
        case RecipeType::None:
            return "None";

        case RecipeType::Salad:
            return "Salad";

        case RecipeType::Burger:
            return "Burger";
    }

    return "Unknown";
}


std::string to_string(const PlayerSnapshot& s)
{
    std::string str =
        "Player " +
        std::to_string(s.playerId) +
        " at (" +
        std::to_string(s.x) +
        "," +
        std::to_string(s.y) +
        ") holding ";

    if (s.heldItemType == ItemType::None)
    {
        return str + "nothing";
    }

    return str + to_string(s.heldItemState) + " " + to_string(s.heldItemType);
}


std::string to_string(const StationSnapshot& s)
{
    std::string str =
        "Station " +
        std::to_string(s.stationId) +
        " ";

    if (!s.occupied)
    {
        return str + "unoccupied";
    }

    str +=
        "with " +
        to_string(s.itemState) +
        " " +
        to_string(s.itemType);

    if (s.itemState == ItemState::Cooking)
    {
        str +=
            " with " +
            std::to_string(s.cookingTimeRemaining) +
            " seconds remaining.";
    }

    return str;
}


std::string to_string(const OrderSnapshot& s)
{
    std::string str;

    if (s.completed)
    {
        str += "Completed ";
    }

    if (s.expired)
    {
        str += "Expired ";
    }

    str +=
        to_string(s.recipe) +
        " order " +
        std::to_string(s.orderId) +
        " with " +
        std::to_string(s.timeRemaining) +
        " seconds remaining";

    return str;
}


std::string to_string(const GameSnapshot& s)
{
    std::string str = "";
    for (int i = 0;
        i < s.playerCount;
        i++)
    {
        str += to_string(s.players[i]) + "\n";
    }

    for (int i = 0;
         i < s.stationCount && i < MAX_STATIONS;
         i++)
    {
        str +=
            to_string(s.stations[i]) +
            "\n";
    }

    for (int i = 0;
         i < s.orderCount && i < MAX_ORDERS;
         i++)
    {
        str +=
            to_string(s.orders[i]) +
            "\n";
    }
    return str + "Score: " + std::to_string(s.score) + " points";
}

std::string to_string(const Status& s) {
    switch(s) {
        case Status::Frame:
            return "Frame";
        case Status::NoData:
            return "NoData";
        case Status::NeedMore:
            return "NeedMore";
        case Status::Error:
            return "Error";
    }
    return "unknown";
}