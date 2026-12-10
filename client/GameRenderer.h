#ifndef GAME_RENDERER_H
#define GAME_RENDERER_H

#include <SFML/Graphics.hpp>
#include <cstdint>
#include <string>
#include <vector>

#include "GameSnapshot.h"

class GameRenderer
{
private:
    static constexpr int TILE_SIZE = 64;
    static constexpr float MOVE_SPEED = 8.0f;

    std::vector<std::string> mapLayout;

    sf::Vector2f player1VisualPosition;
    sf::Vector2f player2VisualPosition;

    bool player1Initialized;
    bool player2Initialized;

    sf::Font font;
    bool fontLoaded;

    // Presentation-only state; never modifies the authoritative snapshot.
    int polishLocalPlayerId = 0;
    // Debug inventory is hidden during normal gameplay.
    bool polishDebugVisible = false;
    bool polishDebugKeyHeld = false;
    bool polishScoreKnown = false;
    int polishPreviousScore = 0;
    int polishScoreGain = 0;
    float polishScoreTimer = 0.f;
    float polishPhase = 0.f;
    void drawPolishEffects(sf::RenderWindow& window, const GameSnapshot& snapshot);

    float orderPopTimers[MAX_ORDERS];
    int previousOrderCount;

public:
    GameRenderer();
    void setLocalPlayerId(int id) { polishLocalPlayerId = id; }

    void update(
        const GameSnapshot& snapshot,
        float deltaTime
    );

    void render(
        sf::RenderWindow& window,
        const GameSnapshot& snapshot
    );

private:
    void drawMap(sf::RenderWindow& window);

    void drawFloorTile(
        sf::RenderWindow& window,
        int x,
        int y
    );

    void drawWall(
        sf::RenderWindow& window,
        int x,
        int y
    );

    void drawCounter(
        sf::RenderWindow& window,
        int x,
        int y
    );

    void drawStation(
        sf::RenderWindow& window,
        char stationType,
        int x,
        int y
    );

    void drawPlayers(
        sf::RenderWindow& window,
        const GameSnapshot& snapshot
    );

    void drawStationItems(
        sf::RenderWindow& window,
        const GameSnapshot& snapshot
    );

    void drawHUD(
        sf::RenderWindow& window,
        const GameSnapshot& snapshot
    );

    void drawOrderCards(
        sf::RenderWindow& window,
        const GameSnapshot& snapshot
    );

    void drawPlayer(
        sf::RenderWindow& window,
        const PlayerSnapshot& player,
        const sf::Vector2f& visualPosition,
        const sf::Color& bodyColor
    );

    void drawHeldItem(
        sf::RenderWindow& window,
        const PlayerSnapshot& player,
        const sf::Vector2f& visualPosition
    );

    void drawItem(
        sf::RenderWindow& window,
        ItemType type,
        ItemState state,
        float x,
        float y
    );

    void drawPlayerAction(
        sf::RenderWindow& window,
        const PlayerSnapshot& player,
        const sf::Vector2f& visualPosition
    );

    void drawPlateContents(
        sf::RenderWindow& window,
        uint8_t contentsMask,
        float x,
        float y
    );

    bool stationPosition(
        int stationId,
        int& x,
        int& y
    ) const;

    sf::Vector2f moveToward(
        const sf::Vector2f& current,
        const sf::Vector2f& target,
        float deltaTime
    );
};

#endif