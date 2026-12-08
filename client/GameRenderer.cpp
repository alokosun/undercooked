#include "GameRenderer.h"

#include <cmath>


GameRenderer::GameRenderer()
    : player1VisualPosition(0.0f, 0.0f),
      player2VisualPosition(0.0f, 0.0f),
      player1Initialized(false),
      player2Initialized(false),
      fontLoaded(false),
      orderPopTimers{0.0f, 0.0f},
      previousOrderCount(0)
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

    mapLayout = {
        "##########",
        "#........#",
        "#..CH.SC.#",
        "#........#",
        "#.C.C.PV.#",
        "#........#",
        "#LTBM....#",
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

    if (snapshot.orderCount > previousOrderCount)
    {
        for (int i = previousOrderCount;
             i < snapshot.orderCount && i < MAX_ORDERS;
             i++)
        {
            orderPopTimers[i] = 0.65f;
        }
    }

    previousOrderCount = snapshot.orderCount;

    for (int i = 0; i < MAX_ORDERS; i++)
    {
        if (orderPopTimers[i] > 0.0f)
        {
            orderPopTimers[i] -= deltaTime;

            if (orderPopTimers[i] < 0.0f)
            {
                orderPopTimers[i] = 0.0f;
            }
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
    drawStationItems(window, snapshot);
    drawPlayers(window, snapshot);
    drawOrderCards(window, snapshot);
    drawHUD(window, snapshot);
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


    if (stationType == 'L' ||
        stationType == 'T' ||
        stationType == 'B' ||
        stationType == 'M')
    {
        ItemType ingredient = ItemType::Lettuce;
        std::string label = "LETTUCE";

        if (stationType == 'T')
        {
            ingredient = ItemType::Tomato;
            label = "TOMATO";
        }
        else if (stationType == 'B')
        {
            ingredient = ItemType::Bun;
            label = "BUN";
        }
        else if (stationType == 'M')
        {
            ingredient = ItemType::Patty;
            label = "PATTY";
        }

        drawItem(
            window,
            ingredient,
            ItemState::Raw,
            centerX,
            centerY + 1.0f
        );

        if (fontLoaded)
        {
            sf::Text text;
            text.setFont(font);
            text.setCharacterSize(9);
            text.setStyle(sf::Text::Bold);
            text.setFillColor(sf::Color::White);
            text.setString(label);
            sf::FloatRect bounds = text.getLocalBounds();
            text.setPosition(
                centerX - bounds.width / 2.0f,
                y * TILE_SIZE + 44.0f
            );
            window.draw(text);
        }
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


void GameRenderer::drawOrderCards(
    sf::RenderWindow& window,
    const GameSnapshot& snapshot
)
{
    const float cardWidth = 150.0f;
    const float cardHeight = 72.0f;
    const float gap = 12.0f;

    for (int i = 0;
         i < snapshot.orderCount && i < MAX_ORDERS;
         i++)
    {
        const OrderSnapshot& order =
            snapshot.orders[i];

        float popProgress = 1.0f;

        if (orderPopTimers[i] > 0.0f)
        {
            popProgress =
                1.0f -
                (orderPopTimers[i] / 0.65f);

            if (popProgress < 0.0f)
                popProgress = 0.0f;

            if (popProgress > 1.0f)
                popProgress = 1.0f;
        }

        float scale =
            0.75f +
            0.25f * popProgress;

        float x =
            640.0f -
            (cardWidth + 14.0f) -
            i * (cardWidth + gap);

        float y =
            10.0f -
            (1.0f - popProgress) * 35.0f;

        sf::RectangleShape card(
            sf::Vector2f(
                cardWidth * scale,
                cardHeight * scale
            )
        );

        card.setPosition(x, y);

        if (order.completed)
        {
            card.setFillColor(
                sf::Color(60, 125, 75, 235)
            );
        }
        else if (order.expired)
        {
            card.setFillColor(
                sf::Color(125, 55, 55, 235)
            );
        }
        else
        {
            card.setFillColor(
                sf::Color(248, 241, 214, 245)
            );
        }

        card.setOutlineThickness(3.0f);
        card.setOutlineColor(
            sf::Color(90, 75, 55)
        );

        window.draw(card);

        if (!fontLoaded)
        {
            continue;
        }

        std::string recipeName = "Order";

        if (order.recipe == RecipeType::Salad)
        {
            recipeName = "SALAD";
        }
        else if (order.recipe == RecipeType::Burger)
        {
            recipeName = "BURGER";
        }

        sf::Text recipeText;
        recipeText.setFont(font);
        recipeText.setString(recipeName);
        recipeText.setCharacterSize(
            static_cast<unsigned int>(
                17.0f * scale
            )
        );
        recipeText.setStyle(sf::Text::Bold);
        recipeText.setFillColor(
            order.completed || order.expired
                ? sf::Color::White
                : sf::Color(55, 45, 35)
        );
        recipeText.setPosition(
            x + 12.0f * scale,
            y + 8.0f * scale
        );
        window.draw(recipeText);

        std::string status;

        if (order.completed)
        {
            status = "DONE";
        }
        else if (order.expired)
        {
            status = "EXPIRED";
        }
        else
        {
            status =
                std::to_string(
                    order.timeRemaining
                ) +
                " sec";
        }

        sf::Text timerText;
        timerText.setFont(font);
        timerText.setString(status);
        timerText.setCharacterSize(
            static_cast<unsigned int>(
                18.0f * scale
            )
        );
        timerText.setStyle(sf::Text::Bold);
        timerText.setFillColor(
            order.completed || order.expired
                ? sf::Color::White
                : sf::Color(185, 70, 45)
        );
        timerText.setPosition(
            x + 12.0f * scale,
            y + 38.0f * scale
        );
        window.draw(timerText);
    }
}


void GameRenderer::drawHUD(
    sf::RenderWindow& window,
    const GameSnapshot& snapshot
)
{
    constexpr float HUD_Y = 512.0f;
    constexpr float HUD_HEIGHT = 88.0f;

    sf::RectangleShape background(
        sf::Vector2f(640.0f, HUD_HEIGHT)
    );

    background.setPosition(
        0.0f,
        HUD_Y
    );

    background.setFillColor(
        sf::Color(24, 27, 31)
    );

    background.setOutlineThickness(2.0f);
    background.setOutlineColor(
        sf::Color(80, 85, 92)
    );

    window.draw(background);

    if (!fontLoaded)
    {
        return;
    }

    sf::Text scoreText;
    scoreText.setFont(font);
    scoreText.setCharacterSize(24);
    scoreText.setStyle(sf::Text::Bold);
    scoreText.setFillColor(sf::Color::White);
    scoreText.setPosition(
        22.0f,
        HUD_Y + 27.0f
    );
    scoreText.setString(
        "Score: " +
        std::to_string(snapshot.score)
    );
    window.draw(scoreText);

    int nearestTime = -1;
    int activeOrders = 0;

    for (int i = 0;
         i < snapshot.orderCount;
         i++)
    {
        const OrderSnapshot& order =
            snapshot.orders[i];

        if (order.completed ||
            order.expired)
        {
            continue;
        }

        activeOrders++;

        if (nearestTime < 0 ||
            order.timeRemaining < nearestTime)
        {
            nearestTime =
                order.timeRemaining;
        }
    }

    sf::Text statusText;
    statusText.setFont(font);
    statusText.setCharacterSize(20);
    statusText.setStyle(sf::Text::Bold);
    statusText.setFillColor(
        sf::Color(225, 228, 235)
    );
    statusText.setPosition(
        240.0f,
        HUD_Y + 30.0f
    );

    if (nearestTime >= 0)
    {
        statusText.setString(
            "Active Orders: " +
            std::to_string(activeOrders) +
            "    Next: " +
            std::to_string(nearestTime) +
            "s"
        );
    }
    else
    {
        statusText.setString(
            "Waiting for next order..."
        );
    }

    window.draw(statusText);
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


    // Clear facing arrow. Interactions target the tile directly
    // in front of this arrow.
    sf::ConvexShape facingArrow;
    facingArrow.setPointCount(3);
    facingArrow.setPoint(0, sf::Vector2f(0.0f, -9.0f));
    facingArrow.setPoint(1, sf::Vector2f(7.0f, 7.0f));
    facingArrow.setPoint(2, sf::Vector2f(-7.0f, 7.0f));
    facingArrow.setFillColor(sf::Color(255, 225, 70));
    facingArrow.setOutlineThickness(2.0f);
    facingArrow.setOutlineColor(sf::Color(45, 35, 20));

    float arrowX = centerX;
    float arrowY = centerY - 28.0f;
    float rotation = 0.0f;

    switch (player.facing)
    {
        case Direction::Up:
            arrowY = centerY - 30.0f;
            rotation = 0.0f;
            break;
        case Direction::Right:
            arrowX = centerX + 30.0f;
            arrowY = centerY + 2.0f;
            rotation = 90.0f;
            break;
        case Direction::Down:
            arrowY = centerY + 32.0f;
            rotation = 180.0f;
            break;
        case Direction::Left:
            arrowX = centerX - 30.0f;
            arrowY = centerY + 2.0f;
            rotation = 270.0f;
            break;
    }

    facingArrow.setPosition(arrowX, arrowY);
    facingArrow.setRotation(rotation);
    window.draw(facingArrow);


    drawHeldItem(
        window,
        player,
        visualPosition
    );

    drawPlayerAction(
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

    float itemX = visualPosition.x + TILE_SIZE / 2.0f;
    float itemY = visualPosition.y - 7.0f;

    drawItem(
        window,
        player.heldItemType,
        player.heldItemState,
        itemX,
        itemY
    );

    if (player.heldItemType == ItemType::Plate)
    {
        drawPlateContents(
            window,
            player.heldPlateContents,
            itemX,
            itemY
        );
    }
}


void GameRenderer::drawItem(
    sf::RenderWindow& window,
    ItemType type,
    ItemState state,
    float x,
    float y
)
{
    switch (type)
    {
        case ItemType::Lettuce:
        {
            if (state == ItemState::Chopped)
            {
                for (int i = 0; i < 5; i++)
                {
                    sf::CircleShape piece(4.0f);
                    piece.setOrigin(4.0f, 4.0f);
                    piece.setPosition(
                        x + static_cast<float>((i % 3) - 1) * 7.0f,
                        y + static_cast<float>((i / 3) * 7 - 3)
                    );
                    piece.setFillColor(sf::Color(95, 205, 80));
                    piece.setOutlineThickness(1.0f);
                    piece.setOutlineColor(sf::Color(45, 120, 45));
                    window.draw(piece);
                }
            }
            else
            {
                sf::CircleShape lettuce(10.0f);
                lettuce.setOrigin(10.0f, 10.0f);
                lettuce.setPosition(x, y);
                lettuce.setFillColor(sf::Color(80, 190, 75));
                lettuce.setOutlineThickness(2.0f);
                lettuce.setOutlineColor(sf::Color(45, 120, 45));
                window.draw(lettuce);
            }
            break;
        }

        case ItemType::Tomato:
        {
            if (state == ItemState::Chopped)
            {
                for (int i = 0; i < 3; i++)
                {
                    sf::CircleShape slice(6.0f);
                    slice.setOrigin(6.0f, 6.0f);
                    slice.setScale(1.0f, 0.45f);
                    slice.setPosition(
                        x + static_cast<float>(i - 1) * 8.0f,
                        y + static_cast<float>((i % 2) * 4)
                    );
                    slice.setFillColor(sf::Color(235, 70, 60));
                    slice.setOutlineThickness(1.5f);
                    slice.setOutlineColor(sf::Color(145, 35, 35));
                    window.draw(slice);
                }
            }
            else
            {
                sf::CircleShape tomato(10.0f);
                tomato.setOrigin(10.0f, 10.0f);
                tomato.setPosition(x, y);
                tomato.setFillColor(sf::Color(225, 60, 55));
                tomato.setOutlineThickness(2.0f);
                tomato.setOutlineColor(sf::Color(145, 35, 35));
                window.draw(tomato);

                sf::CircleShape stem(3.0f);
                stem.setOrigin(3.0f, 3.0f);
                stem.setPosition(x, y - 8.0f);
                stem.setFillColor(sf::Color(60, 150, 55));
                window.draw(stem);
            }
            break;
        }

        case ItemType::Bun:
        {
            sf::CircleShape bun(11.0f);
            bun.setOrigin(11.0f, 11.0f);
            bun.setScale(1.2f, 0.7f);
            bun.setPosition(x, y);
            bun.setFillColor(sf::Color(220, 170, 90));
            bun.setOutlineThickness(1.5f);
            bun.setOutlineColor(sf::Color(150, 105, 55));
            window.draw(bun);
            break;
        }

        case ItemType::Patty:
        {
            sf::CircleShape patty(10.0f);
            patty.setOrigin(10.0f, 10.0f);
            patty.setScale(1.2f, 0.55f);
            patty.setPosition(x, y);

            if (state == ItemState::Raw)
            {
                patty.setFillColor(sf::Color(175, 95, 85));
            }
            else if (state == ItemState::Chopped)
            {
                patty.setFillColor(sf::Color(145, 75, 65));
            }
            else if (state == ItemState::Cooking)
            {
                patty.setFillColor(sf::Color(125, 70, 40));
                patty.setOutlineThickness(3.0f);
                patty.setOutlineColor(sf::Color(245, 150, 45));
            }
            else
            {
                patty.setFillColor(sf::Color(75, 42, 28));
                patty.setOutlineThickness(2.0f);
                patty.setOutlineColor(sf::Color(40, 25, 18));
            }

            window.draw(patty);
            break;
        }

        case ItemType::Plate:
        {
            sf::CircleShape plate(11.0f);
            plate.setOrigin(11.0f, 11.0f);
            plate.setPosition(x, y);
            plate.setFillColor(sf::Color(245, 245, 240));
            plate.setOutlineThickness(2.0f);
            plate.setOutlineColor(sf::Color(160, 165, 170));
            window.draw(plate);
            break;
        }

        case ItemType::None:
        default:
            break;
    }
}


bool GameRenderer::stationPosition(
    int stationId,
    int& x,
    int& y
) const
{
    switch (stationId)
    {
        case 1: x = 1; y = 6; return true;   // lettuce
        case 2: x = 2; y = 6; return true;   // tomato
        case 3: x = 3; y = 6; return true;   // bun
        case 4: x = 4; y = 6; return true;   // patty
        case 5: x = 3; y = 2; return true;   // prep counter
        case 6: x = 7; y = 2; return true;   // prep counter
        case 7: x = 6; y = 4; return true;   // plate
        case 8: x = 7; y = 4; return true;   // serving
        case 9: x = 4; y = 2; return true;   // chopping
        case 10: x = 6; y = 2; return true;  // stove
        case 11: x = 2; y = 4; return true;  // prep counter
        case 12: x = 4; y = 4; return true;  // prep counter
        default: return false;
    }
}


void GameRenderer::drawStationItems(
    sf::RenderWindow& window,
    const GameSnapshot& snapshot
)
{
    for (int i = 0;
         i < snapshot.stationCount && i < MAX_STATIONS;
         i++)
    {
        const StationSnapshot& station =
            snapshot.stations[i];

        if (!station.occupied)
        {
            continue;
        }

        int tileX = 0;
        int tileY = 0;

        if (!stationPosition(
                station.stationId,
                tileX,
                tileY))
        {
            continue;
        }

        float centerX =
            tileX * TILE_SIZE + TILE_SIZE / 2.0f;
        float centerY =
            tileY * TILE_SIZE + TILE_SIZE / 2.0f - 3.0f;

        drawItem(
            window,
            station.itemType,
            station.itemState,
            centerX,
            centerY
        );

        if (station.itemType == ItemType::Plate)
        {
            drawPlateContents(
                window,
                station.plateContents,
                centerX,
                centerY
            );
        }

        if (station.itemState == ItemState::Cooking)
        {
            const float barWidth = 44.0f;
            const float barHeight = 6.0f;
            float progress =
                1.0f -
                static_cast<float>(station.cookingTimeRemaining) / 5.0f;

            if (progress < 0.0f) progress = 0.0f;
            if (progress > 1.0f) progress = 1.0f;

            sf::RectangleShape barBack(
                sf::Vector2f(barWidth, barHeight)
            );
            barBack.setPosition(
                centerX - barWidth / 2.0f,
                tileY * TILE_SIZE + 5.0f
            );
            barBack.setFillColor(sf::Color(45, 45, 45));
            window.draw(barBack);

            sf::RectangleShape barFill(
                sf::Vector2f(barWidth * progress, barHeight)
            );
            barFill.setPosition(
                centerX - barWidth / 2.0f,
                tileY * TILE_SIZE + 5.0f
            );
            barFill.setFillColor(sf::Color(245, 150, 45));
            window.draw(barFill);

            if (fontLoaded)
            {
                sf::Text cookingText;
                cookingText.setFont(font);
                cookingText.setCharacterSize(12);
                cookingText.setStyle(sf::Text::Bold);
                cookingText.setFillColor(sf::Color::White);
                cookingText.setString(
                    "COOKING " +
                    std::to_string(station.cookingTimeRemaining) +
                    "s"
                );
                cookingText.setPosition(
                    centerX - 32.0f,
                    tileY * TILE_SIZE - 12.0f
                );
                window.draw(cookingText);
            }
        }
        else if (station.itemState == ItemState::Cooked &&
                 station.stationId == 10 &&
                 fontLoaded)
        {
            sf::Text readyText;
            readyText.setFont(font);
            readyText.setCharacterSize(13);
            readyText.setStyle(sf::Text::Bold);
            readyText.setFillColor(sf::Color(255, 230, 80));
            readyText.setString("READY!");
            readyText.setPosition(
                centerX - 23.0f,
                tileY * TILE_SIZE - 12.0f
            );
            window.draw(readyText);
        }
    }
}


void GameRenderer::drawPlateContents(
    sf::RenderWindow& window,
    uint8_t contentsMask,
    float x,
    float y
)
{
    // Bit 0 lettuce, bit 1 tomato, bit 2 bun, bit 3 patty.
    // Small pieces are drawn directly on top of the plate so the
    // players can tell what has already been assembled.
    if (contentsMask & (1 << 0))
    {
        sf::CircleShape lettuce(4.5f);
        lettuce.setOrigin(4.5f, 4.5f);
        lettuce.setPosition(x - 5.0f, y + 2.0f);
        lettuce.setFillColor(sf::Color(75, 190, 70));
        window.draw(lettuce);
    }

    if (contentsMask & (1 << 1))
    {
        sf::CircleShape tomato(4.5f);
        tomato.setOrigin(4.5f, 4.5f);
        tomato.setPosition(x + 5.0f, y + 2.0f);
        tomato.setFillColor(sf::Color(225, 55, 50));
        window.draw(tomato);
    }

    if (contentsMask & (1 << 2))
    {
        sf::CircleShape bun(5.0f);
        bun.setOrigin(5.0f, 5.0f);
        bun.setScale(1.2f, 0.65f);
        bun.setPosition(x, y - 3.0f);
        bun.setFillColor(sf::Color(225, 175, 90));
        window.draw(bun);
    }

    if (contentsMask & (1 << 3))
    {
        sf::CircleShape patty(4.5f);
        patty.setOrigin(4.5f, 4.5f);
        patty.setScale(1.2f, 0.6f);
        patty.setPosition(x, y + 4.0f);
        patty.setFillColor(sf::Color(75, 42, 28));
        window.draw(patty);
    }
}


void GameRenderer::drawPlayerAction(
    sf::RenderWindow& window,
    const PlayerSnapshot& player,
    const sf::Vector2f& visualPosition
)
{
    if (player.currentAction == PlayerAction::Idle)
    {
        return;
    }

    std::string label;
    float duration = 0.5f;

    switch (player.currentAction)
    {
        case PlayerAction::PickingUp:
            label = "PICKING UP";
            duration = 0.25f;
            break;
        case PlayerAction::Dropping:
            label = "DROPPING";
            duration = 0.25f;
            break;
        case PlayerAction::Chopping:
            label = "CHOPPING";
            duration = 0.5f;
            break;
        case PlayerAction::Cooking:
            label = "STARTING COOK";
            duration = 0.5f;
            break;
        case PlayerAction::Plating:
            label = "PLATING";
            duration = 0.35f;
            break;
        case PlayerAction::Serving:
            label = "SERVING";
            duration = 0.5f;
            break;
        case PlayerAction::Idle:
        default:
            return;
    }

    float progress =
        1.0f - player.actionTimeRemaining / duration;

    if (progress < 0.0f) progress = 0.0f;
    if (progress > 1.0f) progress = 1.0f;

    float x = visualPosition.x + 8.0f;
    float y = visualPosition.y - 22.0f;

    sf::RectangleShape background(
        sf::Vector2f(48.0f, 6.0f)
    );
    background.setPosition(x, y);
    background.setFillColor(sf::Color(40, 40, 40));
    window.draw(background);

    sf::RectangleShape fill(
        sf::Vector2f(48.0f * progress, 6.0f)
    );
    fill.setPosition(x, y);
    fill.setFillColor(sf::Color(255, 215, 70));
    window.draw(fill);

    if (fontLoaded)
    {
        sf::Text text;
        text.setFont(font);
        text.setCharacterSize(11);
        text.setStyle(sf::Text::Bold);
        text.setFillColor(sf::Color::White);
        text.setString(label);
        text.setPosition(x - 3.0f, y - 15.0f);
        window.draw(text);
    }
}
