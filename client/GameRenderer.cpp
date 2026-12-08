#include "GameRenderer.h"
#include <SFML/Window/Keyboard.hpp>

// Undercooked frontend polish (UI only)
#include <algorithm>
#include <cmath>
#include <string>

namespace frontend_polish {
const sf::Color ink(39, 48, 55), panel(34, 45, 54), card(48, 61, 71);
const sf::Color cream(250, 239, 216), muted(185, 203, 212), gold(255, 210, 82);
const sf::Color green(99, 205, 139), orange(249, 166, 67), red(239, 99, 92);

void rect(sf::RenderWindow& w, float x, float y, float width, float height,
          sf::Color fill, sf::Color edge = sf::Color::Transparent, float outline = 0.f)
{
    sf::RectangleShape s(sf::Vector2f(width, height));
    s.setPosition(x, y); s.setFillColor(fill);
    s.setOutlineColor(edge); s.setOutlineThickness(outline); w.draw(s);
}
void text(sf::RenderWindow& w, const sf::Font& f, const std::string& value,
          float x, float y, unsigned int size, sf::Color color, bool bold = false)
{
    sf::Text t(value, f, size);
    if (bold) t.setStyle(sf::Text::Bold);
    t.setFillColor(color); t.setPosition(x, y); w.draw(t);
}
void dot(sf::RenderWindow& w, float x, float y, float r, sf::Color color)
{
    sf::CircleShape s(r); s.setOrigin(r,r); s.setPosition(x,y);
    s.setFillColor(color); w.draw(s);
}
sf::Color playerColor(int id) { return id == 1 ? sf::Color(65,120,230) : sf::Color(220,70,70); }
const char* itemName(ItemType type)
{
    switch (type) {
        case ItemType::Lettuce: return "Lettuce";
        case ItemType::Tomato: return "Tomato";
        case ItemType::Bun: return "Bun";
        case ItemType::Patty: return "Patty";
        case ItemType::Plate: return "Plate";
        default: return "Empty hands";
    }
}
const char* stateName(ItemState state)
{
    switch (state) {
        case ItemState::Raw: return "Raw";
        case ItemState::Chopped: return "Chopped";
        case ItemState::Cooking: return "Cooking";
        case ItemState::Cooked: return "Cooked";
        default: return "";
    }
}
const char* actionName(PlayerAction action)
{
    switch (action) {
        case PlayerAction::PickingUp: return "Picking up";
        case PlayerAction::Dropping: return "Putting down";
        case PlayerAction::Chopping: return "Chopping";
        case PlayerAction::Cooking: return "Starting stove";
        case PlayerAction::Plating: return "Plating";
        case PlayerAction::Serving: return "Serving";
        default: return "Idle";
    }
}
std::string plateLabel(unsigned int mask)
{
    std::string s;
    const char* names[] = {"Lettuce", "Tomato", "Bun", "Patty"};
    for (unsigned int i=0; i<4; ++i) if (mask & (1u << i)) {
        if (!s.empty()) s += " + ";
        s += names[i];
    }
    return s.empty() ? "Empty plate" : s;
}
const char* stationName(char tile)
{
    switch(tile) {
        case 'L': return "Lettuce crate";
        case 'T': return "Tomato crate";
        case 'B': return "Bun crate";
        case 'M': return "Patty crate";
        case 'H': return "Chopping board";
        case 'S': return "Stove";
        case 'P': return "Plate station";
        case 'V': return "Serving window";
        case 'C': return "Counter";
        case 'I': return "Ingredients";
        default: return "None";
    }
}
char target(const PlayerSnapshot& p, const std::vector<std::string>& map, int& x, int& y)
{
    x = static_cast<int>(std::lround(p.x));
    y = static_cast<int>(std::lround(p.y));
    switch (p.facing) {
        case Direction::Up: --y; break;
        case Direction::Down: ++y; break;
        case Direction::Left: --x; break;
        case Direction::Right: ++x; break;
    }
    if (y < 0 || y >= static_cast<int>(map.size()) || x < 0 ||
        x >= static_cast<int>(map[y].size())) return '.';
    return map[y][x];
}
bool isStation(char tile) { return std::string("LTBMHSPVCI").find(tile) != std::string::npos; }
float clamp01(float f) { return std::max(0.f, std::min(1.f, f)); }
} // namespace frontend_polish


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

    // Animate a score increase only after observing a server-side change.
    polishPhase = std::fmod(polishPhase + std::max(0.f, deltaTime), 60.f);
    polishScoreTimer = std::max(0.f, polishScoreTimer - std::max(0.f, deltaTime));
    if (polishScoreKnown && snapshot.score > polishPreviousScore) {
        polishScoreGain = snapshot.score - polishPreviousScore;
        polishScoreTimer = 1.8f;
    } else if (polishScoreKnown && snapshot.score < polishPreviousScore) {
        polishScoreTimer = 0.f;
    }
    polishPreviousScore = snapshot.score;
    polishScoreKnown = true;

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
    drawPolishEffects(window, snapshot);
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
    using namespace frontend_polish;
    const float px = static_cast<float>(x*TILE_SIZE), py = static_cast<float>(y*TILE_SIZE);
    rect(window, px, py, TILE_SIZE, TILE_SIZE,
         (x+y)%2 == 0 ? sf::Color(231,220,196) : sf::Color(216,204,182));
    // Subtle grout and bevel: no changes to collision or map data.
    rect(window,px,py,TILE_SIZE,1.f,sf::Color(250,241,222));
    rect(window,px,py,1.f,TILE_SIZE,sf::Color(250,241,222));
    rect(window,px,py+TILE_SIZE-1.f,TILE_SIZE,1.f,sf::Color(172,160,140));
    rect(window,px+TILE_SIZE-1.f,py,1.f,TILE_SIZE,sf::Color(172,160,140));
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
    using namespace frontend_polish;
    const float left = 650.f;
    rect(window,640.f,0.f,300.f,600.f,panel);
    rect(window,640.f,0.f,3.f,600.f,sf::Color(91,111,120));
    if (fontLoaded) {
        text(window,font,"UNDERCOOKED",left+8,9,25,cream,true);
        text(window,font,"CUSTOMER ORDERS",left+8,43,12,muted,true);
    }
    for (int i=0; i<snapshot.orderCount && i<MAX_ORDERS && i<2; ++i) {
        const auto& order = snapshot.orders[i];
        const float y = 65.f + i*81.f;
        const bool salad = order.recipe == RecipeType::Salad;
        const bool burger = order.recipe == RecipeType::Burger;
        const float limit = salad ? 120.f : (burger ? 150.f : 1.f);
        const float ratio = order.completed ? 1.f : (order.expired ? 0.f : clamp01(order.timeRemaining/limit));
        const sf::Color accent = order.completed ? green : (order.expired ? red : (ratio > .5f ? green : (ratio > .2f ? orange : red)));
        rect(window,left,y,280.f,74.f,cream);
        rect(window,left,y,4.f,74.f,accent);
        if (salad || burger) {
            drawItem(window,ItemType::Plate,ItemState::Raw,left+28.f,y+30.f);
            drawPlateContents(window,salad ? 3u : 12u,left+28.f,y+30.f);
        }
        if (fontLoaded) {
            text(window,font,salad ? "SALAD" : (burger ? "BURGER" : "ORDER"),left+50,y+5,17,ink,true);
            text(window,font,salad ? "Chopped lettuce + tomato" : (burger ? "Bun + cooked patty" : ""),left+50,y+27,12,ink);
            std::string status = order.completed ? "DONE" : (order.expired ? "EXPIRED" : std::to_string(std::max(0,order.timeRemaining))+"s");
            text(window,font,status,left+50,y+44,14,ink,true);
        }
        rect(window,left+132,y+50,136,8,sf::Color(194,187,171));
        if (ratio > 0.f) rect(window,left+132,y+50,136*ratio,8,accent);
    }
    if (fontLoaded && snapshot.orderCount == 0)
        text(window,font,"Waiting for an order...",left+8,75,14,muted);
}


void GameRenderer::drawHUD(
    sf::RenderWindow& window,
    const GameSnapshot& snapshot
)
{
    using namespace frontend_polish;
    // Keep the playfield and its existing 64-pixel tiles unchanged.
    rect(window,0,512,640,88,panel);
    rect(window,0,512,640,2,sf::Color(91,111,120));
    if (!fontLoaded) return;
    text(window,font,"TEAM SCORE",14,521,12,muted,true);
    text(window,font,std::to_string(snapshot.score),14,539,32,gold,true);
    int active=0, done=0, expired=0;
    for(int i=0;i<snapshot.orderCount && i<MAX_ORDERS;++i) {
        const auto& o=snapshot.orders[i];
        if(o.completed) ++done; else if(o.expired) ++expired; else ++active;
    }
    text(window,font,"Active: "+std::to_string(active)+"   Completed: "+std::to_string(done)+"   Expired: "+std::to_string(expired),220,524,16,cream,true);
    if (polishScoreTimer>0.f) {
        const float rise=(1.f-polishScoreTimer/1.8f)*15.f;
        sf::Color c=green; c.a=static_cast<sf::Uint8>(255.f*clamp01(polishScoreTimer/.45f));
        text(window,font,"+"+std::to_string(polishScoreGain),115,552-rise,23,c,true);
    }

    // Undercooked final UI: bottom-aligned controls
    text(window,font,"CONTROLS",658,478,12,muted,true);
    text(window,font,"WASD / arrows   Move",658,500,14,cream);
    text(window,font,"E   Interact with facing station",658,523,14,cream);
    text(window,font,"Esc   Exit",658,546,14,cream);
    text(window,font,"F3   Toggle debug",658,569,12,muted);

    // Undercooked clean UI: optional chef debug inventory
    // A press toggles once, even if F3 is held over several rendered frames.
    const bool debugKeyDown = window.hasFocus() && sf::Keyboard::isKeyPressed(sf::Keyboard::F3);
    if (debugKeyDown && !polishDebugKeyHeld)
        polishDebugVisible = !polishDebugVisible;
    polishDebugKeyHeld = debugKeyDown;
    if (!polishDebugVisible) return;

    rect(window,658,465,264,1,sf::Color(91,111,120));
    text(window,font,"DEBUG: CHEF INVENTORY",658,233,12,muted,true);
    for(int i=0;i<snapshot.playerCount && i<MAX_PLAYERS && i<2;++i) {
        const auto& p=snapshot.players[i];
        const float y=253.f+i*85.f;
        const bool local=p.playerId==polishLocalPlayerId;
        rect(window,650,y,280,78,card,local?gold:sf::Color::Transparent,local?1.f:0.f);
        dot(window,665,y+14,5,playerColor(p.playerId));
        text(window,font,"P"+std::to_string(p.playerId)+(local?"  YOU":""),676,y+4,15,cream,true);
        if (p.heldItemType!=ItemType::None) {
            drawItem(window,p.heldItemType,p.heldItemState,902.f,y+36.f);
            if (p.heldItemType==ItemType::Plate)
                drawPlateContents(window,p.heldPlateContents,902.f,y+36.f);
        }
        std::string holding=itemName(p.heldItemType);
        if(p.heldItemType==ItemType::Plate) {
            holding=plateLabel(p.heldPlateContents);
            if (holding.size()>26) {
                // Wrap the longest ingredient combinations without hiding them.
                const auto split=holding.rfind(" + ",24);
                if(split!=std::string::npos) {
                    text(window,font,holding.substr(0,split+2),660,y+24,12,cream);
                    holding=holding.substr(split+3);
                    text(window,font,holding,660,y+38,12,cream);
                } else text(window,font,holding,660,y+24,12,cream);
            } else text(window,font,holding,660,y+24,13,cream);
        } else {
            if (p.heldItemType!=ItemType::None && p.heldItemType!=ItemType::Bun)
                holding=std::string(stateName(p.heldItemState))+" "+holding;
            text(window,font,holding,660,y+24,13,cream);
        }
        int tx,ty; const char tile=target(p,mapLayout,tx,ty);
        std::string status = p.currentAction!=PlayerAction::Idle ? actionName(p.currentAction) : (isStation(tile)?std::string("Facing: ")+stationName(tile):"Facing: open space");
        text(window,font,status,660,y+56,12,muted);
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
    const float cx = visualPosition.x + TILE_SIZE / 2.0f;
    const float cy = visualPosition.y + TILE_SIZE / 2.0f;

    // Local coordinates: forward points toward the chef's facing direction.
    sf::Vector2f forward(0.f, 1.f);
    switch (player.facing)
    {
        case Direction::Up:    forward = {0.f, -1.f}; break;
        case Direction::Down:  forward = {0.f,  1.f}; break;
        case Direction::Left:  forward = {-1.f, 0.f}; break;
        case Direction::Right: forward = {1.f,  0.f}; break;
    }
    const sf::Vector2f side(-forward.y, forward.x);
    auto point = [&](float across, float ahead) {
        return sf::Vector2f(cx, cy) + side * across + forward * ahead;
    };
    auto circle = [&](float radius, float across, float ahead,
                      sf::Color color, sf::Color outline, float thickness) {
        sf::CircleShape shape(radius);
        shape.setOrigin(radius, radius);
        shape.setPosition(point(across, ahead));
        shape.setFillColor(color);
        shape.setOutlineColor(outline);
        shape.setOutlineThickness(thickness);
        window.draw(shape);
    };

    // Keep the existing team colors and gold action outline.
    circle(20.f, 0.f, 0.f, bodyColor,
           player.currentAction == PlayerAction::Idle
               ? sf::Color(35, 35, 35) : sf::Color(255, 215, 70),
           player.currentAction == PlayerAction::Idle ? 2.f : 4.f);

    // Hat and face rotate together, rather than just moving a dot.
    const sf::Color white(250, 250, 245);
    const sf::Color hatEdge(195, 198, 200);
    circle(8.f, -8.f, -12.f, white, hatEdge, 1.f);
    circle(9.f, 0.f, -16.f, white, hatEdge, 1.f);
    circle(8.f, 8.f, -12.f, white, hatEdge, 1.f);
    circle(10.f, 0.f, 8.f, sf::Color(247, 200, 155),
           sf::Color(142, 94, 65), 1.f);
    circle(2.f, -4.f, 11.f, sf::Color(35, 35, 35), sf::Color::Transparent, 0.f);
    circle(2.f, 4.f, 11.f, sf::Color(35, 35, 35), sf::Color::Transparent, 0.f);

    // The small gold triangle points to the interaction tile.
    sf::ConvexShape arrow(3);
    arrow.setPoint(0, point(0.f, 29.f));
    arrow.setPoint(1, point(-5.f, 21.f));
    arrow.setPoint(2, point(5.f, 21.f));
    arrow.setFillColor(sf::Color(255, 225, 70));
    arrow.setOutlineColor(sf::Color(65, 45, 25));
    arrow.setOutlineThickness(1.f);
    window.draw(arrow);

    drawHeldItem(window, player, visualPosition);
    drawPlayerAction(window, player, visualPosition);

    if (fontLoaded) {
        // Keep labels compact and anchored to the interpolated chef position.
        frontend_polish::rect(window,visualPosition.x+1.f,visualPosition.y+1.f,
                             22.f,15.f,frontend_polish::ink);
        frontend_polish::text(window,font,"P"+std::to_string(player.playerId),
                             visualPosition.x+3.f,visualPosition.y,11,sf::Color::White,true);
    }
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
            auto piece = [&](float radius, float dx, float dy,
                             float sx, float sy, sf::Color fill,
                             sf::Color edge, float thickness) {
                sf::CircleShape shape(radius);
                shape.setOrigin(radius, radius);
                shape.setPosition(x + dx, y + dy);
                shape.setScale(sx, sy);
                shape.setFillColor(fill);
                shape.setOutlineColor(edge);
                shape.setOutlineThickness(thickness);
                window.draw(shape);
            };

            if (state == ItemState::Raw)
            {
                // Whole pink patty with light marbling.
                piece(11.f, 0.f, 0.f, 1.15f, 0.8f,
                      sf::Color(220, 122, 125), sf::Color(133, 56, 62), 1.5f);
                for (int i = 0; i < 5; ++i)
                    piece(1.5f, (i - 2) * 3.5f, (i % 2 ? 2.f : -2.f),
                          1.4f, 0.6f, sf::Color(255, 196, 187), sf::Color::Transparent, 0.f);
            }
            else if (state == ItemState::Chopped)
            {
                // Separate minced chunks, not another whole oval.
                for (int i = 0; i < 6; ++i)
                {
                    sf::RectangleShape chunk(sf::Vector2f(7.f, 5.f));
                    chunk.setOrigin(3.5f, 2.5f);
                    chunk.setPosition(x + (i % 3 - 1) * 8.f, y + (i / 3) * 8.f - 4.f);
                    chunk.setRotation(i % 2 ? 23.f : -18.f);
                    chunk.setFillColor(i % 2 ? sf::Color(168, 66, 69) : sf::Color(205, 94, 96));
                    chunk.setOutlineThickness(1.f);
                    chunk.setOutlineColor(sf::Color(116, 45, 49));
                    window.draw(chunk);
                }
            }
            else if (state == ItemState::Cooking)
            {
                // Orange rim indicates an active stove.
                piece(11.f, 0.f, 0.f, 1.15f, 0.8f,
                      sf::Color(154, 82, 45), sf::Color(255, 163, 51), 3.f);
                for (int i = 0; i < 3; ++i)
                {
                    sf::RectangleShape steam(sf::Vector2f(2.f, 7.f));
                    steam.setPosition(x + (i - 1) * 7.f, y - 15.f);
                    steam.setRotation(-20.f);
                    steam.setFillColor(sf::Color(250, 250, 240, 210));
                    window.draw(steam);
                }
            }
            else if (state == ItemState::Cooked)
            {
                // Brown patty with visible grill marks.
                piece(11.f, 0.f, 0.f, 1.15f, 0.8f,
                      sf::Color(112, 65, 40), sf::Color(55, 30, 20), 2.f);
                for (int i = -1; i <= 1; ++i)
                {
                    sf::RectangleShape grill(sf::Vector2f(2.f, 11.f));
                    grill.setOrigin(1.f, 5.5f);
                    grill.setPosition(x + i * 5.f, y);
                    grill.setRotation(25.f);
                    grill.setFillColor(sf::Color(48, 27, 20));
                    window.draw(grill);
                }
            }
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
    // The mask describes ingredient presence, not quantities or cooking state.
    const bool lettuce = (contentsMask & 1u) != 0;
    const bool tomato  = (contentsMask & 2u) != 0;
    const bool bun     = (contentsMask & 4u) != 0;
    const bool patty   = (contentsMask & 8u) != 0;

    auto oval = [&](float radius, float dx, float dy, float sx, float sy,
                    sf::Color fill, sf::Color edge, float thickness) {
        sf::CircleShape shape(radius);
        shape.setOrigin(radius, radius);
        shape.setPosition(x + dx, y + dy);
        shape.setScale(sx, sy);
        shape.setFillColor(fill);
        shape.setOutlineColor(edge);
        shape.setOutlineThickness(thickness);
        window.draw(shape);
    };

    // Build recognizable ingredient graphics within the existing plate rim.
    if (bun)
    {
        oval(7.f, 0.f, 0.f, 1.05f, 0.8f, sf::Color(226, 173, 91),
             sf::Color(155, 102, 50), 0.7f);
        for (int i = -1; i <= 1; ++i)
            oval(0.8f, i * 3.f, -3.f, 1.5f, 0.7f,
                 sf::Color(255, 238, 187), sf::Color::Transparent, 0.f);
    }
    if (patty)
    {
        const float dy = bun ? 3.f : 0.f;
        // Neutral meat color: the mask alone cannot prove it is cooked.
        oval(6.f, 0.f, dy, 1.15f, 0.55f, sf::Color(140, 86, 68),
             sf::Color(83, 46, 35), 0.8f);
    }
    if (lettuce)
    {
        const float dx = tomato ? -4.f : 0.f;
        const float dy = (bun || patty) ? -5.f : 0.f;
        for (int i = 0; i < 5; ++i)
        {
            const float offsets[5][2] = {{-2.f,-3.f},{2.f,-2.f},{-3.f,1.f},{2.f,2.f},{0.f,4.f}};
            oval(2.8f, dx + offsets[i][0], dy + offsets[i][1], 1.f, 0.75f,
                 i % 2 ? sf::Color(121, 204, 70) : sf::Color(63, 155, 66),
                 sf::Color(41, 111, 49), 0.4f);
        }
    }
    if (tomato)
    {
        const float dx = lettuce ? 4.f : 0.f;
        const float dy = (bun || patty) ? -4.f : 0.f;
        for (int i = 0; i < 2; ++i)
        {
            const float px = dx + (i ? 1.5f : -1.f);
            const float py = dy + (i ? 2.5f : -2.5f);
            oval(3.2f, px, py, 1.f, 0.75f, sf::Color(232, 62, 51),
                 sf::Color(158, 39, 36), 0.6f);
            oval(1.2f, px, py, 1.f, 0.7f, sf::Color(255, 162, 126),
                 sf::Color::Transparent, 0.f);
        }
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


void GameRenderer::drawPolishEffects(sf::RenderWindow& window, const GameSnapshot& snapshot)
{
    using namespace frontend_polish;
    for (int i=0;i<snapshot.playerCount && i<MAX_PLAYERS && i<2;++i) {
        const auto& p=snapshot.players[i];
        int tx,ty; char tile=target(p,mapLayout,tx,ty);
        if (!isStation(tile)) continue;
        const bool local=p.playerId==polishLocalPlayerId;
        const float inset=local?2.f:6.f;
        rect(window,tx*TILE_SIZE+inset,ty*TILE_SIZE+inset,
             TILE_SIZE-2*inset,TILE_SIZE-2*inset,sf::Color::Transparent,
             local?gold:playerColor(p.playerId),2.f);
        if (p.currentAction==PlayerAction::Chopping && tile=='H') {
            // Small animated food-preparation sparks, driven by the snapshot action.
            for(int k=0;k<4;++k) {
                float t=std::fmod(polishPhase*3.f+k*.25f,1.f);
                float angle=k*1.57f;
                sf::Color c=gold; c.a=static_cast<sf::Uint8>(220.f*(1.f-t));
                dot(window,(tx+.5f)*TILE_SIZE+std::cos(angle)*t*22.f,
                    (ty+.5f)*TILE_SIZE+std::sin(angle)*t*22.f,2.5f,c);
            }
        }
    }
    for(int i=0;i<snapshot.stationCount && i<MAX_STATIONS;++i) {
        const auto& s=snapshot.stations[i];
        if (!s.occupied || s.itemState!=ItemState::Cooking) continue;
        int x,y; if (!stationPosition(s.stationId,x,y)) continue;
        const float cx=(x+.5f)*TILE_SIZE, cy=(y+.5f)*TILE_SIZE;
        // Steam stays inside the stove tile so it does not obscure a chef.
        for(int k=0;k<3;++k) {
            const float t=std::fmod(polishPhase*.85f+k/3.f,1.f);
            sf::Color steam(255,249,230,static_cast<sf::Uint8>(175.f*(1.f-t)));
            dot(window,cx+(k-1)*9.f+std::sin(t*6.f+k)*3.f,cy-8.f-19.f*t,2.f+2.f*t,steam);
        }
        // Existing stove progress rendering stays in place.
        rect(window,x*TILE_SIZE+5.f,y*TILE_SIZE+5.f,TILE_SIZE-10.f,TILE_SIZE-10.f,
             sf::Color::Transparent,sf::Color(255,158,65,170),1.f);
    }
}

