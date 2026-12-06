#include "GameRenderer.h"

#include <cmath>


GameRenderer::GameRenderer()
    : player1VisualPosition(0.0f, 0.0f),
      player2VisualPosition(0.0f, 0.0f),
      player1Initialized(false),
      player2Initialized(false)
{
    mapLayout = {
        "##########",
        "#........#",
        "#.ICH.SC.#",
        "#........#",
        "#.C.C.PV.#",
        "#........#",
        "#........#",
        "##########"
    };
}


void GameRenderer::update(
    const GameSnapshot& snapshot,
    float deltaTime
)
{
    if (snapshot.playerCount >= 1)
    {
        sf::Vector2f player1Target(
            snapshot.players[0].x * TILE_SIZE,
            snapshot.players[0].y * TILE_SIZE
        );

        if (!player1Initialized)
        {
            player1VisualPosition = player1Target;
            player1Initialized = true;
        }
        else
        {
            player1VisualPosition =
                moveToward(
                    player1VisualPosition,
                    player1Target,
                    deltaTime
                );
        }
    }

    if (snapshot.playerCount >= 2)
    {
        sf::Vector2f player2Target(
            snapshot.players[1].x * TILE_SIZE,
            snapshot.players[1].y * TILE_SIZE
        );

        if (!player2Initialized)
        {
            player2VisualPosition = player2Target;
            player2Initialized = true;
        }
        else
        {
            player2VisualPosition =
                moveToward(
                    player2VisualPosition,
                    player2Target,
                    deltaTime
                );
        }
    }
}


sf::Vector2f GameRenderer::moveToward(
    const sf::Vector2f& current,
    const sf::Vector2f& target,
    float deltaTime
)
{
    sf::Vector2f difference =
        target - current;

    float distance = std::sqrt(
        difference.x * difference.x +
        difference.y * difference.y
    );

    if (distance < 0.5f)
    {
        return target;
    }

    float interpolation =
        MOVE_SPEED * deltaTime;

    if (interpolation > 1.0f)
    {
        interpolation = 1.0f;
    }

    return current +
        difference * interpolation;
}


void GameRenderer::render(
    sf::RenderWindow& window,
    const GameSnapshot& snapshot
)
{
    drawMap(window);
    drawPlayers(window, snapshot);
}


void GameRenderer::drawFloorTile(
    sf::RenderWindow& window,
    int x,
    int y
)
{
    sf::RectangleShape floor(
        sf::Vector2f(
            static_cast<float>(TILE_SIZE),
            static_cast<float>(TILE_SIZE)
        )
    );

    if ((x + y) % 2 == 0)
    {
        floor.setFillColor(
            sf::Color(224, 216, 196)
        );
    }
    else
    {
        floor.setFillColor(
            sf::Color(210, 202, 184)
        );
    }

    floor.setPosition(
        static_cast<float>(x * TILE_SIZE),
        static_cast<float>(y * TILE_SIZE)
    );

    floor.setOutlineThickness(1.0f);
    floor.setOutlineColor(
        sf::Color(185, 178, 163)
    );

    window.draw(floor);
}


void GameRenderer::drawWall(
    sf::RenderWindow& window,
    int x,
    int y
)
{
    sf::RectangleShape wall(
        sf::Vector2f(
            static_cast<float>(TILE_SIZE),
            static_cast<float>(TILE_SIZE)
        )
    );

    wall.setPosition(
        static_cast<float>(x * TILE_SIZE),
        static_cast<float>(y * TILE_SIZE)
    );

    wall.setFillColor(
        sf::Color(60, 65, 70)
    );

    wall.setOutlineThickness(-3.0f);
    wall.setOutlineColor(
        sf::Color(35, 38, 42)
    );

    window.draw(wall);

    sf::RectangleShape top(
        sf::Vector2f(
            static_cast<float>(TILE_SIZE),
            10.0f
        )
    );

    top.setPosition(
        static_cast<float>(x * TILE_SIZE),
        static_cast<float>(y * TILE_SIZE)
    );

    top.setFillColor(
        sf::Color(90, 96, 102)
    );

    window.draw(top);
}


void GameRenderer::drawCounter(
    sf::RenderWindow& window,
    int x,
    int y
)
{
    sf::RectangleShape base(
        sf::Vector2f(
            56.0f,
            48.0f
        )
    );

    base.setPosition(
        x * TILE_SIZE + 4.0f,
        y * TILE_SIZE + 12.0f
    );

    base.setFillColor(
        sf::Color(105, 75, 52)
    );

    base.setOutlineThickness(2.0f);
    base.setOutlineColor(
        sf::Color(65, 45, 30)
    );

    window.draw(base);

    sf::RectangleShape top(
        sf::Vector2f(
            58.0f,
            13.0f
        )
    );

    top.setPosition(
        x * TILE_SIZE + 3.0f,
        y * TILE_SIZE + 8.0f
    );

    top.setFillColor(
        sf::Color(175, 150, 120)
    );

    window.draw(top);
}


void GameRenderer::drawStation(
    sf::RenderWindow& window,
    char stationType,
    int x,
    int y
)
{
    drawCounter(window, x, y);

    float centerX =
        x * TILE_SIZE + TILE_SIZE / 2.0f;

    float centerY =
        y * TILE_SIZE + TILE_SIZE / 2.0f;


    if (stationType == 'I')
    {
        sf::RectangleShape crate(
            sf::Vector2f(30.0f, 24.0f)
        );

        crate.setOrigin(
            15.0f,
            12.0f
        );

        crate.setPosition(
            centerX,
            centerY + 4.0f
        );

        crate.setFillColor(
            sf::Color(155, 100, 55)
        );

        crate.setOutlineThickness(2.0f);
        crate.setOutlineColor(
            sf::Color(85, 55, 30)
        );

        window.draw(crate);

        sf::CircleShape ingredient(7.0f);

        ingredient.setOrigin(
            7.0f,
            7.0f
        );

        ingredient.setPosition(
            centerX,
            centerY
        );

        ingredient.setFillColor(
            sf::Color(80, 190, 70)
        );

        window.draw(ingredient);
    }


    else if (stationType == 'H')
    {
        sf::RectangleShape board(
            sf::Vector2f(38.0f, 24.0f)
        );

        board.setOrigin(
            19.0f,
            12.0f
        );

        board.setPosition(
            centerX,
            centerY + 5.0f
        );

        board.setFillColor(
            sf::Color(210, 165, 105)
        );

        window.draw(board);

        sf::RectangleShape knife(
            sf::Vector2f(30.0f, 4.0f)
        );

        knife.setOrigin(
            15.0f,
            2.0f
        );

        knife.setPosition(
            centerX,
            centerY
        );

        knife.setRotation(-25.0f);

        knife.setFillColor(
            sf::Color(215, 220, 225)
        );

        window.draw(knife);
    }


    else if (stationType == 'S')
    {
        sf::RectangleShape stove(
            sf::Vector2f(42.0f, 34.0f)
        );

        stove.setOrigin(
            21.0f,
            17.0f
        );

        stove.setPosition(
            centerX,
            centerY + 4.0f
        );

        stove.setFillColor(
            sf::Color(55, 58, 63)
        );

        window.draw(stove);

        sf::CircleShape burner1(7.0f);

        burner1.setOrigin(
            7.0f,
            7.0f
        );

        burner1.setPosition(
            centerX - 10.0f,
            centerY
        );

        burner1.setFillColor(
            sf::Color(220, 70, 50)
        );

        window.draw(burner1);

        sf::CircleShape burner2(7.0f);

        burner2.setOrigin(
            7.0f,
            7.0f
        );

        burner2.setPosition(
            centerX + 10.0f,
            centerY
        );

        burner2.setFillColor(
            sf::Color(220, 70, 50)
        );

        window.draw(burner2);
    }


    else if (stationType == 'P')
    {
        sf::CircleShape plate(15.0f);

        plate.setOrigin(
            15.0f,
            15.0f
        );

        plate.setPosition(
            centerX,
            centerY + 3.0f
        );

        plate.setFillColor(
            sf::Color(245, 245, 240)
        );

        plate.setOutlineThickness(3.0f);
        plate.setOutlineColor(
            sf::Color(180, 185, 190)
        );

        window.draw(plate);
    }


    else if (stationType == 'V')
    {
        sf::RectangleShape serveWindow(
            sf::Vector2f(42.0f, 28.0f)
        );

        serveWindow.setOrigin(
            21.0f,
            14.0f
        );

        serveWindow.setPosition(
            centerX,
            centerY + 3.0f
        );

        serveWindow.setFillColor(
            sf::Color(100, 170, 205)
        );

        serveWindow.setOutlineThickness(3.0f);
        serveWindow.setOutlineColor(
            sf::Color(55, 100, 125)
        );

        window.draw(serveWindow);
    }


    else if (stationType == 'C')
    {
        sf::RectangleShape prep(
            sf::Vector2f(34.0f, 22.0f)
        );

        prep.setOrigin(
            17.0f,
            11.0f
        );

        prep.setPosition(
            centerX,
            centerY + 4.0f
        );

        prep.setFillColor(
            sf::Color(190, 150, 95)
        );

        window.draw(prep);
    }
}


void GameRenderer::drawMap(
    sf::RenderWindow& window
)
{
    for (std::size_t y = 0;
         y < mapLayout.size();
         y++)
    {
        for (std::size_t x = 0;
             x < mapLayout[y].size();
             x++)
        {
            char tile =
                mapLayout[y][x];

            if (tile == '#')
            {
                drawWall(
                    window,
                    static_cast<int>(x),
                    static_cast<int>(y)
                );

                continue;
            }


            drawFloorTile(
                window,
                static_cast<int>(x),
                static_cast<int>(y)
            );


            if (tile != '.')
            {
                drawStation(
                    window,
                    tile,
                    static_cast<int>(x),
                    static_cast<int>(y)
                );
            }
        }
    }
}


void GameRenderer::drawPlayers(
    sf::RenderWindow& window,
    const GameSnapshot& snapshot
)
{
    if (snapshot.playerCount >= 1)
    {
        drawPlayer(
            window,
            snapshot.players[0],
            player1VisualPosition,
            sf::Color(65, 120, 230)
        );
    }

    if (snapshot.playerCount >= 2)
    {
        drawPlayer(
            window,
            snapshot.players[1],
            player2VisualPosition,
            sf::Color(220, 70, 70)
        );
    }
}


void GameRenderer::drawPlayer(
    sf::RenderWindow& window,
    const PlayerSnapshot& player,
    const sf::Vector2f& visualPosition,
    const sf::Color& bodyColor
)
{
    float centerX =
        visualPosition.x +
        TILE_SIZE / 2.0f;

    float centerY =
        visualPosition.y +
        TILE_SIZE / 2.0f;


    // Body
    sf::CircleShape body(20.0f);

    body.setOrigin(
        20.0f,
        20.0f
    );

    body.setPosition(
        centerX,
        centerY + 5.0f
    );

    body.setFillColor(bodyColor);

    if (player.currentAction !=
        PlayerAction::Idle)
    {
        body.setOutlineThickness(4.0f);
        body.setOutlineColor(
            sf::Color(255, 215, 70)
        );
    }
    else
    {
        body.setOutlineThickness(2.0f);
        body.setOutlineColor(
            sf::Color(35, 35, 35)
        );
    }

    window.draw(body);


    // Chef hat
    sf::CircleShape hat1(8.0f);

    hat1.setOrigin(
        8.0f,
        8.0f
    );

    hat1.setPosition(
        centerX - 9.0f,
        centerY - 18.0f
    );

    hat1.setFillColor(
        sf::Color(245, 245, 245)
    );

    window.draw(hat1);


    sf::CircleShape hat2(9.0f);

    hat2.setOrigin(
        9.0f,
        9.0f
    );

    hat2.setPosition(
        centerX,
        centerY - 22.0f
    );

    hat2.setFillColor(
        sf::Color(250, 250, 250)
    );

    window.draw(hat2);


    sf::CircleShape hat3(8.0f);

    hat3.setOrigin(
        8.0f,
        8.0f
    );

    hat3.setPosition(
        centerX + 9.0f,
        centerY - 18.0f
    );

    hat3.setFillColor(
        sf::Color(245, 245, 245)
    );

    window.draw(hat3);


    // Facing indicator
    sf::CircleShape facingDot(4.0f);

    facingDot.setOrigin(
        4.0f,
        4.0f
    );

    float dotX = centerX;
    float dotY = centerY;

    switch (player.facing)
    {
        case Direction::Up:
            dotY -= 14.0f;
            break;

        case Direction::Down:
            dotY += 17.0f;
            break;

        case Direction::Left:
            dotX -= 15.0f;
            break;

        case Direction::Right:
            dotX += 15.0f;
            break;
    }

    facingDot.setPosition(
        dotX,
        dotY
    );

    facingDot.setFillColor(
        sf::Color(25, 25, 25)
    );

    window.draw(facingDot);


    drawHeldItem(
        window,
        player,
        visualPosition
    );
}


void GameRenderer::drawHeldItem(
    sf::RenderWindow& window,
    const PlayerSnapshot& player,
    const sf::Vector2f& visualPosition
)
{
    if (player.heldItemType ==
        ItemType::None)
    {
        return;
    }

    drawItem(
        window,
        player.heldItemType,
        visualPosition.x +
            TILE_SIZE / 2.0f,
        visualPosition.y - 7.0f
    );
}


void GameRenderer::drawItem(
    sf::RenderWindow& window,
    ItemType type,
    float x,
    float y
)
{
    switch (type)
    {
        case ItemType::Lettuce:
        {
            sf::CircleShape lettuce(10.0f);

            lettuce.setOrigin(
                10.0f,
                10.0f
            );

            lettuce.setPosition(x, y);

            lettuce.setFillColor(
                sf::Color(80, 190, 75)
            );

            lettuce.setOutlineThickness(2.0f);
            lettuce.setOutlineColor(
                sf::Color(45, 120, 45)
            );

            window.draw(lettuce);

            break;
        }


        case ItemType::Tomato:
        {
            sf::CircleShape tomato(10.0f);

            tomato.setOrigin(
                10.0f,
                10.0f
            );

            tomato.setPosition(x, y);

            tomato.setFillColor(
                sf::Color(225, 60, 55)
            );

            tomato.setOutlineThickness(2.0f);
            tomato.setOutlineColor(
                sf::Color(145, 35, 35)
            );

            window.draw(tomato);

            sf::CircleShape stem(3.0f);

            stem.setOrigin(
                3.0f,
                3.0f
            );

            stem.setPosition(
                x,
                y - 8.0f
            );

            stem.setFillColor(
                sf::Color(60, 150, 55)
            );

            window.draw(stem);

            break;
        }


        case ItemType::Bun:
        {
            sf::CircleShape bun(11.0f);

            bun.setOrigin(
                11.0f,
                11.0f
            );

            bun.setScale(
                1.2f,
                0.7f
            );

            bun.setPosition(x, y);

            bun.setFillColor(
                sf::Color(220, 170, 90)
            );

            window.draw(bun);

            break;
        }


        case ItemType::Patty:
        {
            sf::CircleShape patty(10.0f);

            patty.setOrigin(
                10.0f,
                10.0f
            );

            patty.setScale(
                1.2f,
                0.55f
            );

            patty.setPosition(x, y);

            patty.setFillColor(
                sf::Color(95, 55, 35)
            );

            window.draw(patty);

            break;
        }


        case ItemType::Plate:
        {
            sf::CircleShape plate(11.0f);

            plate.setOrigin(
                11.0f,
                11.0f
            );

            plate.setPosition(x, y);

            plate.setFillColor(
                sf::Color(245, 245, 240)
            );

            plate.setOutlineThickness(2.0f);
            plate.setOutlineColor(
                sf::Color(160, 165, 170)
            );

            window.draw(plate);

            break;
        }


        case ItemType::None:
        default:
            break;
    }
}