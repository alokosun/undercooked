#ifndef LOBBY_RENDERER_H
#define LOBBY_RENDERER_H

#include <SFML/Graphics.hpp>
#include <vector>

#include "api.h"

class LobbyRenderer
{
private:
    sf::Font font;
    bool fontLoaded = false;
    float pulse = 0.0f;

public:
    LobbyRenderer();

    void update(float deltaTime);

    void render(
        sf::RenderWindow& window,
        const std::vector<Lobbied_Player>& players,
        short localNetworkId,
        bool readySent
    );

private:
    void drawText(
        sf::RenderWindow& window,
        const std::string& value,
        float x,
        float y,
        unsigned int size,
        const sf::Color& color,
        bool bold = false
    );

    void drawCenteredText(
        sf::RenderWindow& window,
        const std::string& value,
        float centerX,
        float y,
        unsigned int size,
        const sf::Color& color,
        bool bold = false
    );
};

#endif
