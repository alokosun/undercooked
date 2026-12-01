#include "api.h"

#include <algorithm>
#include <cmath>
#include <iostream>

Network_API::Network_API(bool host_) {
    platform_init();

    host = host_;

    //TCP socket creation
    TCP = tcp_create();
    if (!valid_socket(TCP)) {
        std::cerr << "TCP creation failed \n";
        close();
        return;
    }

    //bind TCP socket
    if (host) {
        if (!bind_port(TCP, TCP_PORT)) {
            std::cerr << "Bind failed\n";
            close_socket(TCP);
            platform_shutdown();
            close();
            return;
        }
    }

    //TODO: UDP SOCKET CREATION

    //TODO: bind UDP socket

}

bool Network_API::TCP_connect_with_client() {
    if (!listen_on(TCP, 5)) {
        std::cerr << "Listen failed\n";
        close_socket(TCP);
        close();
        return false;
    }

    std::cout << "Waiting for client...\n";

    Result result;
    Address peer;

    Socket client = accept_client(TCP, &peer, &result);

    if (!valid_socket(client)) {
        std::cerr << "Accept failed\n";
        close_socket(TCP);
        close();
        return false;
    }

    clients.push_back(client);

    std::cout << "Connected to " << peer.to_string() << "\n";
    return true;
}

bool Network_API::TCP_connect_to_server(const std::string& hostname) {
    if (!resolve(hostname, TCP_PORT, server)) {
        std::cerr << "Resolving hostname failed" << std::endl;
        return false;
    }
    std::cout << "Resolved: " << server.to_string() << "\n";

    IoResult connection = connect_to(TCP, server);

    if (connection.result != Result::Ok) {
        std::cerr << "Connect failed: "
                  << connection.os_error << "\n";
        return false;
    }

    std::cout << "Connected to host\n";
    return true;
}

//Adds TCP bit stream to FrameAccumulator
bool Network_API::receive_TCP_stream() {
    // Receive raw TCP information
    uint8_t buffer[MAX_PACKET_SIZE];
    IoResult received;
    if (host) received = tcp_recv(clients[0], buffer, sizeof(buffer) - 1);
    else received = tcp_recv(TCP, buffer, sizeof(buffer) - 1);

    if (received.result != Result::Ok || received.bytes < 0) {
        std::cerr << "Receive of bit stream failed" << std::endl;
        return false;
    }
    //send to FrameAccumulator and get next frame.
    frames.append(buffer, received.bytes);

    //huzzah success
    return true;
}

static std::string to_string(const Status& s) {
    switch(s) {
        case Status::Frame:
            return "Frame";
        case Status::NeedMore:
            return "NeedMore";
        case Status::Error:
            return "Error";
    }
}

bool Network_API::next_TCP_message(Frame& F) {
    Status s = frames.next(F);
    //std::cout << "Frame status " << to_string(s) << std::endl;
    
    //make sure entire frame is extracted
    if (s != Status::Frame) {
        if (s == Status::NeedMore) std::cerr << "TCP packet not received in its entirety" << std::endl;
        else std::cerr << "Error occurred when extracting frame" << std::endl;
        return false;
    }

    return true;
}

bool Network_API::send_Ping() {
    size_t packet_size = 10;
    uint8_t buffer[packet_size];
    Buffer_Writer W = Buffer_Writer(buffer, packet_size);
    TCP_Ping p {};
    encode(W, p);
    return TCP_send(TcpType::Ping, buffer, W);
}

bool Network_API::send_PingReturn() {
    size_t packet_size = 10;
    uint8_t buffer[packet_size];
    Buffer_Writer W = Buffer_Writer(buffer, packet_size);
    TCP_PingReturn p {};
    encode(W, p);
    return TCP_send(TcpType::PingReturn, buffer, W);
}

void Network_API::close() {
    close_socket(TCP);
    close_socket(UDP);
    platform_shutdown();
}

bool Network_API::TCP_send(TcpType type, const uint8_t* buffer, const Buffer_Writer& W) {
    std::vector<uint8_t> packet;
    if (!build_frame(uint8_t(type), buffer, W.size(), packet)) return false;
    IoResult R;
    R = tcp_send(TCP, packet.data(), packet.size());
    if (R.result != Result::Ok) {
        std::cout << "Error: " << std::to_string(R.os_error) << std::endl;
        return false;
    }

    return true;
}

uint8_t* broadcast_snapshot(const OrderSnapshot& s) {
    size_t capacity = MAX_PACKET_SIZE;
    uint8_t buffer[capacity];
    Buffer_Writer w = Buffer_Writer(buffer, capacity);

    encode(w, to_protocol(s));

    //TODO: IMPLEMENT NETWORKING
    //THIS IS TEMPORARY AND DOES CAUSE A MEMORY LEAK
    return buffer;

    delete[] buffer;
}

// ============================================================
// ORDER SNAPSHOT to/from protocol
// ============================================================

UDP_OrderSnapshot to_protocol(const OrderSnapshot& s)
{
    return UDP_OrderSnapshot {
        to_uint8(s.orderId),
        uint8_t(s.recipe),
        uint16_t(s.timeRemaining),
        s.completed,
        s.expired
    };
}

OrderSnapshot from_protocol(const UDP_OrderSnapshot& su)
{
    return OrderSnapshot {
        int(su.id),
        RecipeType(su.type),
        int(su.time_remaining),
        su.completed,
        su.expired
    };
}


// ============================================================
// STATION SNAPSHOT to/from protocol
// ============================================================

UDP_StationSnapshot to_protocol(const StationSnapshot& s)
{
    return UDP_StationSnapshot {
        to_uint8(s.stationId),
        s.occupied,
        uint8_t(s.itemType),
        uint8_t(s.itemState),
        to_uint16(s.cookingTimeRemaining)
    };
}

StationSnapshot from_protocol(const UDP_StationSnapshot& su)
{
    return StationSnapshot {
        int(su.id),
        su.occupied,
        ItemType(su.item_type),
        ItemState(su.item_state),
        int(su.cooking_time_remaining)
    };
}


// ============================================================
// PLAYER ACTION FLAGS
// ============================================================

// Converts the player's current game action into a bit flag
// for UDP transmission.
uint8_t player_action_to_flags(PlayerAction action)
{
    switch (action)
    {
        case PlayerAction::Chopping:
            return kFlagChopping;

        case PlayerAction::Cooking:
            return kFlagCooking;

        case PlayerAction::Plating:
            return kFlagPlating;

        case PlayerAction::Serving:
            return kFlagServing;

        case PlayerAction::PickingUp:
            return kFlagPickup;

        case PlayerAction::Dropping:
            return kFlagDrop;

        case PlayerAction::Idle:
        default:
            return 0;
    }
}


// ============================================================
// PLAYER SNAPSHOT to/from protocol
// ============================================================

// ItemType::None is value 0, so heldItemType can be sent
// directly without shifting its value.
//
// Facing and currentAction are also copied into the UDP
// player snapshot.

UDP_PlayerSnapshot to_protocol(const PlayerSnapshot& s)
{
    return UDP_PlayerSnapshot {
        to_uint8(s.playerId),
        to_int16(s.x),
        to_int16(s.y),
        uint8_t(s.facing),
        uint8_t(s.heldItemType),
        player_action_to_flags(s.currentAction)
    };
}

PlayerSnapshot from_protocol(const UDP_PlayerSnapshot& su)
{
    PlayerSnapshot snapshot{};

    snapshot.playerId = int(su.id);
    snapshot.x = float(su.x);
    snapshot.y = float(su.y);

    snapshot.heldItemType =
        static_cast<ItemType>(su.held);

    snapshot.facing =
        static_cast<Direction>(su.facing);

    if (su.flags & kFlagChopping)
    {
        snapshot.currentAction = PlayerAction::Chopping;
    }
    else if (su.flags & kFlagCooking)
    {
        snapshot.currentAction = PlayerAction::Cooking;
    }
    else if (su.flags & kFlagPlating)
    {
        snapshot.currentAction = PlayerAction::Plating;
    }
    else if (su.flags & kFlagServing)
    {
        snapshot.currentAction = PlayerAction::Serving;
    }
    else if (su.flags & kFlagPickup)
    {
        snapshot.currentAction = PlayerAction::PickingUp;
    }
    else if (su.flags & kFlagDrop)
    {
        snapshot.currentAction = PlayerAction::Dropping;
    }
    else
    {
        snapshot.currentAction = PlayerAction::Idle;
    }

    return snapshot;
}


// ============================================================
// GAME SNAPSHOT to/from protocol
// ============================================================

UDP_Snapshot to_protocol(const GameSnapshot& s)
{
    UDP_Snapshot s_out{};

    // -----------------------------
    // Players
    // -----------------------------

    s_out.players[0] = to_protocol(s.player1);
    s_out.players[1] = to_protocol(s.player2);

    s_out.num_players = MAX_PLAYERS;


    // -----------------------------
    // Stations
    // -----------------------------

    uint8_t stationCounter = 0;

    for (int i = 0;
         i < s.stationCount && i < MAX_STATIONS;
         i++)
    {
        s_out.stations[stationCounter] =
            to_protocol(s.stations[i]);

        stationCounter++;
    }

    s_out.num_stations = stationCounter;


    // -----------------------------
    // Orders
    // -----------------------------

    uint8_t orderCounter = 0;

    for (int i = 0;
         i < s.orderCount && i < MAX_ORDERS;
         i++)
    {
        s_out.orders[orderCounter] =
            to_protocol(s.orders[i]);

        orderCounter++;
    }

    s_out.num_orders = orderCounter;


    // -----------------------------
    // Score
    // -----------------------------

    s_out.score = to_uint16(s.score);

    return s_out;
}


GameSnapshot from_protocol(const UDP_Snapshot& su)
{
    GameSnapshot s{};

    // -----------------------------
    // Players
    // -----------------------------

    s.player1 = from_protocol(su.players[0]);
    s.player2 = from_protocol(su.players[1]);


    // -----------------------------
    // Stations
    // -----------------------------

    s.stationCount =
        std::min<int>(su.num_stations, MAX_STATIONS);

    for (int i = 0; i < s.stationCount; i++)
    {
        s.stations[i] =
            from_protocol(su.stations[i]);
    }


    // -----------------------------
    // Orders
    // -----------------------------

    s.orderCount =
        std::min<int>(su.num_orders, MAX_ORDERS);

    for (int i = 0; i < s.orderCount; i++)
    {
        s.orders[i] =
            from_protocol(su.orders[i]);
    }


    // -----------------------------
    // Score
    // -----------------------------

    s.score = su.score;

    return s;
}


// ============================================================
// UNIT CONVERSIONS
// ============================================================

uint8_t to_uint8(int i)
{
    if (i < 0)
    {
        return 0;
    }

    if (i > 255)
    {
        return 255;
    }

    return uint8_t(i);
}


uint16_t to_uint16(int i)
{
    if (i < 0)
    {
        return 0;
    }

    if (i > 0xFFFF)
    {
        return 0xFFFF;
    }

    return uint16_t(i);
}


int16_t to_int16(float f)
{
    f = std::round(f);

    return static_cast<int16_t>(f);
}