#include "LobbyRenderer.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace
{
const sf::Color background(25, 34, 42);
const sf::Color panel(34, 45, 54);
const sf::Color card(48, 61, 71);
const sf::Color cream(250, 239, 216);
const sf::Color muted(185, 203, 212);
const sf::Color gold(255, 210, 82);
const sf::Color green(99, 205, 139);
const sf::Color red(239, 99, 92);
const sf::Color blue(65, 120, 230);

void drawRect(
    sf::RenderWindow& window,
    float x,
    float y,
    float width,
    float height,
    const sf::Color& fill,
    const sf::Color& outline = sf::Color::Transparent,
    float outlineThickness = 0.0f
)
{
    sf::RectangleShape shape(
        sf::Vector2f(width, height)
    );

    shape.setPosition(x, y);
    shape.setFillColor(fill);
    shape.setOutlineColor(outline);
    shape.setOutlineThickness(outlineThickness);

    window.draw(shape);
}
}

LobbyRenderer::LobbyRenderer()
{
    const char* fontPaths[] = {
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/liberation2/LiberationSans-Regular.ttf",
        "/usr/share/fonts/truetype/freefont/FreeSans.ttf",
        "/mnt/c/Windows/Fonts/arial.ttf"
    };

    for (const char* path : fontPaths)
    {
        if (font.loadFromFile(path))
        {
            fontLoaded = true;
            break;
        }
    }
}

void LobbyRenderer::update(float deltaTime)
{
    pulse += std::max(0.0f, deltaTime);

    if (pulse > 1000.0f)
    {
        pulse = std::fmod(pulse, 1000.0f);
    }
}

void LobbyRenderer::drawText(
    sf::RenderWindow& window,
    const std::string& value,
    float x,
    float y,
    unsigned int size,
    const sf::Color& color,
    bool bold
)
{
    if (!fontLoaded)
    {
        return;
    }

    sf::Text text;
    text.setFont(font);
    text.setString(value);
    text.setCharacterSize(size);
    text.setFillColor(color);

    if (bold)
    {
        text.setStyle(sf::Text::Bold);
    }

    text.setPosition(x, y);
    window.draw(text);
}

void LobbyRenderer::drawCenteredText(
    sf::RenderWindow& window,
    const std::string& value,
    float centerX,
    float y,
    unsigned int size,
    const sf::Color& color,
    bool bold
)
{
    if (!fontLoaded)
    {
        return;
    }

    sf::Text text;
    text.setFont(font);
    text.setString(value);
    text.setCharacterSize(size);
    text.setFillColor(color);

    if (bold)
    {
        text.setStyle(sf::Text::Bold);
    }

    sf::FloatRect bounds =
        text.getLocalBounds();

    text.setPosition(
        centerX - bounds.width / 2.0f,
        y
    );

    window.draw(text);
}

void LobbyRenderer::render(
    sf::RenderWindow& window,
    const std::vector<Lobbied_Player>& players,
    short localNetworkId,
    bool readySent
)
{
    window.clear(background);

    drawRect(
        window,
        135.0f,
        55.0f,
        670.0f,
        490.0f,
        panel,
        sf::Color(91, 111, 120),
        2.0f
    );

    drawCenteredText(
        window,
        "UNDERCOOKED",
        470.0f,
        78.0f,
        34,
        cream,
        true
    );

    drawCenteredText(
        window,
        "GAME LOBBY",
        470.0f,
        124.0f,
        17,
        muted,
        true
    );

    drawCenteredText(
        window,
        "Waiting for two chefs",
        470.0f,
        154.0f,
        14,
        muted
    );

    for (int slot = 0;
         slot < MAX_PLAYERS;
         ++slot)
    {
        const float y =
            205.0f + slot * 115.0f;

        const Lobbied_Player* player =
            nullptr;

        if (slot <
            static_cast<int>(
                players.size()
            ))
        {
            player = &players[slot];
        }

        bool local =
            player != nullptr &&
            player->id == localNetworkId;

        sf::Color edge =
            local
                ? gold
                : sf::Color(78, 96, 108);

        drawRect(
            window,
            220.0f,
            y,
            500.0f,
            88.0f,
            card,
            edge,
            local ? 3.0f : 1.0f
        );

        sf::CircleShape chefDot(9.0f);
        chefDot.setOrigin(9.0f, 9.0f);
        chefDot.setPosition(
            255.0f,
            y + 44.0f
        );

        chefDot.setFillColor(
            slot == 0
                ? blue
                : sf::Color(220, 70, 70)
        );

        window.draw(chefDot);

        if (player != nullptr)
        {
            std::string label =
                "PLAYER " +
                std::to_string(slot + 1);

            if (local)
            {
                label += "  -  YOU";
            }

            drawText(
                window,
                label,
                285.0f,
                y + 13.0f,
                13,
                muted,
                true
            );

            drawText(
                window,
                player->name,
                285.0f,
                y + 37.0f,
                23,
                cream,
                true
            );

            if (player->ready)
            {
                drawText(
                    window,
                    "READY",
                    610.0f,
                    y + 31.0f,
                    19,
                    green,
                    true
                );
            }
            else
            {
                drawText(
                    window,
                    "NOT READY",
                    573.0f,
                    y + 31.0f,
                    17,
                    red,
                    true
                );
            }
        }
        else
        {
            drawText(
                window,
                "PLAYER " +
                    std::to_string(slot + 1),
                285.0f,
                y + 14.0f,
                13,
                muted,
                true
            );

            drawText(
                window,
                "Waiting for player...",
                285.0f,
                y + 39.0f,
                20,
                muted
            );
        }
    }

    bool bothReady =
        players.size() >=
            static_cast<std::size_t>(
                MAX_PLAYERS
            );

    if (bothReady)
    {
        for (const auto& player : players)
        {
            if (!player.ready)
            {
                bothReady = false;
                break;
            }
        }
    }

    if (bothReady)
    {
        drawCenteredText(
            window,
            "All chefs ready - starting game...",
            470.0f,
            448.0f,
            18,
            green,
            true
        );
    }
    else if (readySent)
    {
        drawCenteredText(
            window,
            "You are ready. Waiting for the other chef...",
            470.0f,
            448.0f,
            17,
            green,
            true
        );
    }
    else
    {
        const float glow =
            0.65f +
            0.35f *
                std::sin(pulse * 3.0f);

        sf::Color prompt = gold;
        prompt.a =
            static_cast<sf::Uint8>(
                180.0f +
                75.0f * glow
            );

        drawCenteredText(
            window,
            "Press ENTER or R when you are ready",
            470.0f,
            448.0f,
            18,
            prompt,
            true
        );
    }

    drawCenteredText(
        window,
        "ESC  Leave lobby",
        470.0f,
        494.0f,
        13,
        muted
    );

    window.display();
}
