#include "api.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include "string_helpers.h"

Network_API::Network_API(bool host_) {
    platform_init();

    host = host_;
    id = INVALID_ID;
    UDP_registered = false;
    valid = false;

    //TCP socket creation
    TCP.ID = TCP_ID;
    TCP.socket = tcp_create();
    if (!valid_socket(TCP.socket)) {
        std::cerr << "TCP creation failed \n";
        close();
        return;
    }

    if (host) {
        //bind TCP socket
        if (!bind_port(TCP.socket, TCP_PORT)) {
            std::cerr << "Bind failed\n";
            close_socket(TCP.socket);
            platform_shutdown();
            close();
            return;
        }

        //listen for clients
        if (!listen_on(TCP.socket, 5)) {
            std::cerr << "Listen failed\n";
            close_socket(TCP.socket);
            close();
            return;
        }

        //set to nonblocking socket
        if (!set_nonblocking(TCP.socket)) {
            std::cerr << "Setting TCP socket nonblocking failed\n";
            close();
            return;
        }
    }

    //Create UDP socket
    UDP.ID = UDP_ID;
    UDP.socket = udp_create();
    if (!valid_socket(UDP.socket)) {
        std::cerr << "Error creating UDP Socket" << std::endl;
        close();
        return;
    }

    //bind UDP socket (host only)
    if (!bind_port(UDP.socket, UDP_PORT)) {
        std::cerr << "Error binding UDP Port" << std::endl;
        close();
        return;
    }

    //set UDP socket to nonblocking
    if (!set_nonblocking(UDP.socket)) {
        std::cerr << "Setting UDP socket nonblocking failed" << std::endl;
        close();
        return;
    }

    valid = true;
}

void Network_API::update(std::vector<short>& clients_with_messages) {
    //poll items and ensure things are readable and writable
    std::vector<PollItem> items;

    if (!host) { //client only listens via TCP
        PollItem p {};
        p.socket = TCP.socket;
        p.want_read = true;
        if (!TCP.queue.empty()) p.want_write = true;
        items.push_back(p);
        
    } else { //host listens to all clients
        for (unsigned int i = 0; i < clients.size(); i++) {
            if (!valid_socket(clients[i].socket)) continue;
            PollItem p {};
            p.socket = clients[i].socket;
            p.want_read = true;
            if (!clients[i].queue.empty()) p.want_write = true;
            p.index = i;
            items.push_back(p);
        }
    }

    poll_sockets(items.data(), items.size(), 100);
    //handle sockets
    if (!host) { //client
        PollItem& p = items[0];
        if (p.error) {
            std::cout << "Error with server socket. Could not read" << std::endl;
            return;
        }
        if (p.can_read) receive_TCP_stream(TCP);

        if (p.can_write) flush_TCP_queue(TCP);

        items.push_back(p);

    } else { //host
        for (unsigned int i = 0; i < items.size(); i++) {
            if (!valid_socket(clients[i].socket)) continue;
            PollItem& p = items[i];
            short index = p.index;
            if (p.error) {
                std::cout << "Error with socked tied to address " << clients[i].address.to_string() << std::endl;
                continue;
            }

            if (p.can_read) if (receive_TCP_stream(clients[index]) > 0) 
                clients_with_messages.push_back(clients[index].ID); 

            if (p.can_write) flush_TCP_queue(clients[index]);
        }

        //remove invalid sockets
        unsigned int i = 0;
        while (i < clients.size()) {
            if (!valid_socket(clients[i].socket)) {
                remove_client_index(LeaveReason::ConnectionLost, i);
                continue;
            }
            i++;
        }
    }

    //receive all available UDP packets up until there is nothing to receive
    while (true) {
        if (UDP_receive() == UDP_ReceiveResult::NoData)
            break;
    }

    if (!host &&
        id != INVALID_ID &&
        !UDP_registered) {
        send_UDP_Registration();
    }

}

short Network_API::TCP_connect_with_client() {
    if (!host) return false;

    Connection con {};
    Result result;
    con.socket = accept_client(TCP.socket, &con.address, &result);
    if (result == Result::WouldBlock) return INVALID_ID;
    if (!valid_socket(con.socket)) {
        std::cerr << "Accept client failed\n";
        close_socket(con.socket);
        return INVALID_ID;
    }

    //set nonblocking socket
    if (!set_nonblocking(con.socket)) {
        std::cerr << "Setting socket nonblocking failed" << std::endl;
        close_socket(con.socket);
        return INVALID_ID;
    }

    //set id
    con.ID = id_counter;
    id_counter++;

    clients.push_back(con);

    std::cout << "Connected to " << con.address.to_string() << "\n";
    return con.ID;
}

bool Network_API::TCP_connect_to_server(const std::string& hostname) {
    if (host) return false;

    std::cout << "HOSTNAME: " << hostname << std::endl;

    if (!resolve(hostname, TCP_PORT, server)) {
        std::cerr << "Resolving TCP hostname failed" << std::endl;
        return false;
    }
    std::cout << "Resolved TCP hostname to: " << server.to_string() << "\n";

    std::cout << "HOSTNAME: " << hostname << std::endl;

    if (!resolve(hostname, UDP_PORT, UDP.UDP_address)) {
        std::cerr << "Resolving UDP hostname failed. Current address:" << UDP.UDP_address.to_string() << std::endl;
        return false;   
    }

    std::cout << "Resolve UDP hostname to " << UDP.UDP_address.to_string() << std::endl;

    IoResult connection = connect_to(TCP.socket, server);

    if (connection.result != Result::Ok) {
        std::cerr << "Connect failed: "
                  << connection.os_error << "\n";
        return false;
    }

    std::cout << "Connected to host\n";

    return true;
}

bool Network_API::next_TCP_message(Frame& F, short client_id) {
    Status s;
    if (!host) { //client only sends to host
        s = TCP.frames.next(F);
    } else { //iterate through clients
        short index = find_client(client_id);
        if (index < 0) return false;
        s = clients[index].frames.next(F);
    }
    
    //make sure entire frame is extracted
    if (s != Status::Frame) {
        if (s == Status::NeedMore) std::cerr << "TCP packet not received in its entirety" << std::endl;
        else if (s != Status::NoData) std::cerr << "Error occurred when extracting frame: " << to_string(s) << std::endl;
        return false;
    }

    // Client learns its server-assigned ID from the Welcome frame.
    // UDP registration must not begin until this ID is known.
    if (!host &&
        F.type == static_cast<uint8_t>(TcpType::Welcome)) {
        Buffer_Reader R(F.data.data(), F.data.size());
        TCP_Welcome welcome {};
        decode(R, welcome);

        if (!R.ok()) {
            std::cerr << "Failed to decode TCP Welcome frame" << std::endl;
            return false;
        }

        id = static_cast<short>(welcome.id);
    }

    return true;
}

bool Network_API::send_TCP_Ping(short client_id) {
    size_t packet_size = 10;
    uint8_t buffer[packet_size];
    Buffer_Writer W = Buffer_Writer(buffer, packet_size);
    Ping p {};
    encode(W, p);
    return TCP_queue(TcpType::Ping, buffer, W.size(), client_id);
}

bool Network_API::send_TCP_PingReturn(short client_id) {
    size_t packet_size = 10;
    uint8_t buffer[packet_size];
    Buffer_Writer W = Buffer_Writer(buffer, packet_size);
    PingReturn p {};
    encode(W, p);
    return TCP_queue(TcpType::PingReturn, buffer, W.size(), client_id);
}

bool Network_API::send_TCP_Hello(const std::string& name) {
    if (host) return false; //client only

    if (name.size() > NAME_LENGTH_LIMIT) {
        std::cerr << "Name too long" << std::endl;
        return false;
    }

    TCP_Hello hello {};
    hello.name = name;

    size_t len = NAME_LENGTH_LIMIT + 5;
    uint8_t buffer[len];
    Buffer_Writer w = Buffer_Writer(buffer, len);

    encode(w, hello);
    return TCP_queue(TcpType::Hello, buffer, w.size());
}

bool Network_API::send_TCP_Welcome(short client_id) {
    if (!host) return false; //host only

    TCP_Welcome welcome = {static_cast<uint8_t>(client_id)};
    size_t len = 20;
    uint8_t buffer[len];
    Buffer_Writer w = Buffer_Writer(buffer, len);
    encode(w, welcome);
    return TCP_queue(TcpType::Welcome, buffer, w.size(), client_id);
}

bool Network_API::send_TCP_Reject(RejectReason reason, short client_id) {
    if (!host) return false; //host only
    
    TCP_Reject reject {};
    reject.reason = reason;

    size_t len = 10;
    uint8_t buffer[len];
    Buffer_Writer w = Buffer_Writer(buffer, len);
    encode(w, reject);
    return TCP_queue(TcpType::Reject, buffer, w.size(), client_id);
}

bool Network_API::send_TCP_LobbyState(const std::vector<Lobbied_Player>& lobbied_players, short client_id) {
    if (!host) return false; //host only

    TCP_LobbyState state = to_protocol(lobbied_players);

    size_t len = MAX_TCP_SIZE;
    uint8_t buffer[len];

    Buffer_Writer w = Buffer_Writer(buffer, len);
    encode(w, state);

    return TCP_queue(TcpType::LobbyState, buffer, w.size(), client_id);
}

bool Network_API::send_TCP_Ready() {
    if (host) return false; //client only

    TCP_Ready R = {true};
    size_t len = 5;
    uint8_t buffer[len];
    Buffer_Writer w = Buffer_Writer(buffer, len);
    encode(w, R);

    return TCP_queue(TcpType::Ready, buffer, w.size());

}

bool Network_API::send_TCP_Start(const Map& m, short client_id) {
    if (!host) return false; //host only

    TCP_Start start = to_protocol(m);
    size_t len = MAX_TCP_SIZE;
    uint8_t buffer[len];
    Buffer_Writer w = Buffer_Writer(buffer, len);
    encode(w, start);

    return TCP_queue(TcpType::Start, buffer, w.size(), client_id);
}

bool Network_API::send_TCP_Leave() {
    if (host) return false; //client only

    size_t len = 2;
    uint8_t buffer[len];
    buffer[0] = 0;
    buffer[1] = 0;
    return TCP_queue(TcpType::Leave, buffer, 0);
}

bool Network_API::send_TCP_PlayerLeft(LeaveReason reason, short id_left, short client_id) {
    if (!host) return false; //host only

    TCP_PlayerLeft pl {};
    pl.id = id_left;
    pl.reason = reason;

    size_t len = 20;
    uint8_t buffer[len];
    Buffer_Writer w = Buffer_Writer(buffer, len);

    encode(w, pl);

    return TCP_queue(TcpType::PlayerLeft, buffer, w.size(), client_id);
}

bool Network_API::next_UDP_message(Datagram& D, short client_id) {
    //set target
    Connection* target = &UDP;
    if (host) { //host means target is a specific client
        short index = find_client(client_id);
        if (index < 0) return false;
        target = &clients[index];
    }

    if (target->datagrams.empty()) return false; //check for no UDP messages
    //obtain message
    else {
        D = target->datagrams.front();
        target->datagrams.pop();
        return true;
    }

}

bool Network_API::send_UDP_Ping(short client_id) {
    size_t packet_size = 10;
    uint8_t buffer[packet_size];
    Buffer_Writer W = Buffer_Writer(buffer, packet_size);
    Ping p {};
    encode(W, p);
    return UDP_send(UdpType::Ping, buffer, W.size(), client_id);
}

bool Network_API::send_UDP_PingReturn(short client_id) {
    size_t packet_size = 10;
    uint8_t buffer[packet_size];
    Buffer_Writer W = Buffer_Writer(buffer, packet_size);
    PingReturn p {};
    encode(W, p);
    return UDP_send(UdpType::PingReturn, buffer, W.size(), client_id);
}

bool Network_API::send_UDP_Registration() {
    if (host) return false; //client only

    size_t len = 10;
    uint8_t buffer[len];
    Buffer_Writer w = Buffer_Writer(buffer, len);
    UDP_Registration R = {static_cast<uint8_t>(id)};
    encode(w, R);
    return UDP_send(UdpType::Registration, buffer, w.size());
}

bool Network_API::send_UDP_RegistrationACK(short client_id) {
    if (!host) return false; //host only

    size_t len = 10;
    uint8_t buffer[len];
    Buffer_Writer w = Buffer_Writer(buffer, len);
    UDP_RegistrationACK R = {static_cast<uint8_t>(client_id)};
    encode(w, R);
    return UDP_send(UdpType::Registration_ACK, buffer, w.size(), client_id);
}

bool Network_API::send_UDP_Input(uint8_t flags) {
    if (host) return false; //client only

    size_t len = 5;
    uint8_t buffer[len];
    Buffer_Writer w = Buffer_Writer(buffer, len);
    UDP_InputPacket I = {flags};
    encode(w, I);
    return UDP_send(UdpType::Input, buffer, w.size());
}

bool Network_API::send_UDP_Snapshot(const GameSnapshot& s, short client_id) {
    if (!host) return false; //host only

    size_t len = MAX_UDP_SIZE;
    uint8_t buffer[len];
    Buffer_Writer w = Buffer_Writer(buffer, len);
    UDP_Snapshot snap = to_protocol(s);
    encode(w, snap);
    return UDP_send(UdpType::Snapshot, buffer, w.size(), client_id);
}

bool Network_API::remove_client(LeaveReason reason, short client_id) {
    short index = find_client(client_id);
    if (index < 0) return false;
    return remove_client_index(reason, index);
}

bool Network_API::client_removed(short client_id, LeaveReason* reason) {
    if (departed_clients.find(client_id) == departed_clients.end())  return false;
    if (reason) *reason = departed_clients[client_id];
    return true;
}

void Network_API::close() {
    close_socket(TCP.socket);
    close_socket(UDP.socket);
    for (unsigned int i = 0; i < clients.size(); i++) {
        close_socket(clients[i].socket);
    }
    platform_shutdown();
    valid = false;
}

//Adds TCP bit stream to FrameAccumulator
int Network_API::receive_TCP_stream(Connection& con) {
    // Receive raw TCP information
    uint8_t buffer[MAX_PACKET_SIZE];
    IoResult received;

    received = tcp_recv(con.socket, buffer, sizeof(buffer) - 1);
    if (received.result == Result::WouldBlock) return 0;
    if (received.result != Result::Ok || received.bytes < 0) {
        std::cerr << "Client disconnected or socket failed at address " << con.address.to_string() << std::endl;
        con.socket = Socket(-1);
        return -1;
    }
    std::cout << "Received " << received.bytes << " bytes from address " << con.address.to_string() << std::endl;

    con.frames.append(buffer, received.bytes);
    if (con.frames.has_failed()) {
        std::cerr << "FrameAccumulator for address " << con.address.to_string() << "overflown." << std::endl;
        return -1;
    }
    return received.bytes;
}

int Network_API::flush_TCP_queue(Connection& con) {
    IoResult sent = con.queue.flush(con.socket);
    if (sent.result != Result::Ok) {
        std::cerr << "Error sending to address " << con.address.to_string() << ": " << std::to_string(sent.os_error) << std::endl;
        return -1;
    }
    std::cout << "Sent " << sent.bytes << " to address " << con.address.to_string() << std::endl;
    return sent.bytes;
}

bool Network_API::TCP_queue(TcpType type, const uint8_t* buffer, size_t len, short client_id) {
    //handle broadcast
    if (client_id == BROADCAST) {
        //queue for every single client
        bool happy = true;
        for (unsigned int i = 0; i < clients.size(); i++) {
            happy = happy && TCP_queue(type, buffer, len, clients[i].ID);
        }
        return happy;
    }
    
    Connection* target = &TCP;
    if (host) {
        short index = find_client(client_id);
        if (index < 0) return false;
        target = &clients[index];
    }
    
    std::vector<uint8_t> packet;
    if (!build_frame(uint8_t(type), buffer, len, packet)) return false;
    if (!target->queue.enqueue(packet.data(), packet.size())) {
        std::cerr << "Queue of address " << target->address.to_string() << " is full" << std::endl;
        return false;
    }
    return true;
}

bool Network_API::UDP_send(UdpType type, const uint8_t* buffer, size_t len, short client_id) {
    Connection* con = &UDP;
    if (host) { //host activities
        //handle broadcast
        if (client_id == BROADCAST) {
            bool out = true;
            for (unsigned int i = 0; i < clients.size(); i++) {
                out = out && UDP_send(type, buffer, len, clients[i].ID);
            }
            return out;
        }
        
        //find client index
        short index = find_client(client_id);
        if (index < 0) return false;
        con = &clients[index];
    }

    std::vector<uint8_t> datagram;
    write_udp_datagram(buffer, len, type, id, datagram);

    IoResult R = udp_send(
        UDP.socket,
        con->UDP_address,
        datagram.data(),
        datagram.size()
    );

    if (R.result != Result::Ok) {
        std::cerr << "Failed to send UDP Datagram to address " << con->address.to_string() << std::endl;
        return false;
    }

    return true;
}

UDP_ReceiveResult Network_API::UDP_receive() {
    //receive packet
    uint8_t buffer[MAX_UDP_SIZE];
    size_t len = MAX_UDP_SIZE;
    Address ad;
    IoResult R = udp_recv(
        UDP.socket,
        buffer,
        len,
        &ad
    ); 

    //handle would block
    if (R.result == Result::WouldBlock || R.result == Result::Ignorable) return UDP_ReceiveResult::NoData;

    //handle failures
    if ((R.result != Result::Ok) || R.bytes < 0) {
        std::cerr << "Receiving UDP datagram failed."
                << "\nResult: " << static_cast<int>(R.result)
                << "\nOS error: " << R.os_error
                << std::endl;
        return UDP_ReceiveResult::Discarded;
    }

    //parse through datagram
    Datagram D;
    UdpCheck check = parse_udp_datagram(buffer, R.bytes, D);
    if (check != UdpCheck::Ok) {
        std::cerr << "Error with received UDP datagram: " << to_string(check) << std::endl;
        return UDP_ReceiveResult::Discarded;
    }

    //handle Registration datagrams
    if (host && D.type == static_cast<uint8_t>(UdpType::Registration)) {
        Buffer_Reader R = Buffer_Reader(D.data.data(), D.data.size());
        UDP_Registration r {};
        decode(R, r);
        int index = find_client(r.player_id);
        if (index < 0) {
            std::cerr << "Registration id received that does not match an existing player" << std::endl;
            return UDP_ReceiveResult::Discarded;
        }
        clients[index].UDP_address = ad;
        clients[index].UDP_registered = true;
        send_UDP_RegistrationACK(clients[index].ID);
        return UDP_ReceiveResult::Received;
    }

    //handle RegistrationACK
    if (!host && D.type == static_cast<uint8_t>(UdpType::Registration_ACK)) {
        Buffer_Reader R = Buffer_Reader(D.data.data(), D.data.size());
        UDP_RegistrationACK r {};
        decode(R, r);
        if (r.player_id != id) {
            std::cerr << "id received from server does NOT match internal id" << std::endl;
            return UDP_ReceiveResult::Discarded;
        }
        UDP_registered = true;
        return UDP_ReceiveResult::Received;
    }

    //decide where datagram go
    if (!host) UDP.datagrams.push(D); //client -> goes to UDP
    else { //host... must get packaged with a client
        int index = find_client(D.client_id);
        if (index < 0) return UDP_ReceiveResult::Discarded;
        clients[index].datagrams.push(D);
    }
    return UDP_ReceiveResult::Received;
}

short Network_API::find_client(short client_id) {
    if (client_id == INVALID_ID) return -1;
    for (unsigned int i = 0; i < clients.size(); i++) {
        if (clients[i].ID == client_id) {
            return i;
        }
    }
    std::cerr << "Invalid client ID" << std::endl;
    return -1;
}

bool Network_API::remove_client_index(LeaveReason reason, short index)
{
    if (index < 0 || index >= static_cast<short>(clients.size()))
    {
        return false;
    }

    close_socket(clients[index].socket);

    departed_clients[clients[index].ID] = reason;

    clients.erase(
        clients.begin() + index
    );

    return true;
}

//FRAME DECODING
/*
Return types:

*/
bool interpret_frame(const Frame& frame, void* output) {
    Buffer_Reader R = Buffer_Reader(frame.data.data(), frame.data.size());
    TCP_LobbyState lobbystate;
    TCP_Start start;

    switch (static_cast<TcpType>(frame.type)) {
        case TcpType::Hello:
            decode(R, *static_cast<TCP_Hello*>(output));
            return true;
        case TcpType::Welcome:
            decode(R, *static_cast<TCP_Welcome*>(output));
            return true;
        case TcpType::Reject:
            decode(R, *static_cast<TCP_Reject*>(output));
            return true;
        case TcpType::LobbyState:
            decode(R, lobbystate);
            from_protocol(lobbystate, *static_cast<std::vector<Lobbied_Player>*>(output));
            return true;
        case TcpType::Ready:
            decode(R, *static_cast<TCP_Ready*>(output));
            return true;
        case TcpType::Start:
            decode(R, start);
            *static_cast<Map*>(output) = from_protocol(start);
            return true;
        case TcpType::Leave:
            decode(R, *static_cast<TCP_Leave*>(output));
            return true;
        case TcpType::PlayerLeft:
            decode(R, *static_cast<TCP_PlayerLeft*>(output));
            return true;
        case TcpType::Ping:
            decode(R, *static_cast<Ping*>(output));
            return true;
        case TcpType::PingReturn:
            decode(R, *static_cast<PingReturn*>(output));
            return true;
    }

    return false;
}

bool interpret_datagram(const Datagram& D, void* output) {
    Buffer_Reader R = Buffer_Reader(D.data.data(), D.data.size());

    UDP_Snapshot snapshot;

    switch(static_cast<UdpType>(D.type)) {
        case UdpType::Input:
            decode(R, *static_cast<UDP_InputPacket*>(output));
            return true;
        case UdpType::Snapshot:
            decode(R, snapshot);
            *static_cast<GameSnapshot*>(output) = from_protocol(snapshot);
            return true;
        case UdpType::Ping:
            decode(R, *static_cast<Ping*>(output));
            return true;
        case UdpType::PingReturn:
            decode(R, *static_cast<PingReturn*>(output));
            return true;
        case UdpType::Registration:
            decode(R, *static_cast<UDP_Registration*>(output));
            return true;
        case UdpType::Registration_ACK:
            decode(R, *static_cast<UDP_RegistrationACK*>(output));
            return true;
    }

    return false;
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
        s.plateContents,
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
        su.plate_contents,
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

void flags_to_player_action(PlayerSnapshot& snapshot, uint8_t flags) {
    if (flags & kFlagChopping)
    {
        snapshot.currentAction = PlayerAction::Chopping;
    }
    else if (flags & kFlagCooking)
    {
        snapshot.currentAction = PlayerAction::Cooking;
    }
    else if (flags & kFlagPlating)
    {
        snapshot.currentAction = PlayerAction::Plating;
    }
    else if (flags & kFlagServing)
    {
        snapshot.currentAction = PlayerAction::Serving;
    }
    else if (flags & kFlagPickup)
    {
        snapshot.currentAction = PlayerAction::PickingUp;
    }
    else if (flags & kFlagDrop)
    {
        snapshot.currentAction = PlayerAction::Dropping;
    }
    else
    {
        snapshot.currentAction = PlayerAction::Idle;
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
        uint8_t(s.heldItemState),
        s.heldPlateContents,
        player_action_to_flags(s.currentAction),
        to_uint8(static_cast<int>(s.actionTimeRemaining * 10.0f))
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

    snapshot.heldItemState =
        static_cast<ItemState>(su.held_state);

    snapshot.heldPlateContents =
        su.held_plate_contents;

    snapshot.facing =
        static_cast<Direction>(su.facing);

    flags_to_player_action(snapshot, su.flags);

    snapshot.actionTimeRemaining =
        static_cast<float>(su.action_time_tenths) / 10.0f;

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

    for (int i = 0;
        i < s.playerCount && i < MAX_PLAYERS;
        i++) 
    {
        s_out.players[i] = to_protocol(s.players[i]);
    }

    s_out.num_players = s.playerCount;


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

    s.playerCount =
        std::min<int>(su.num_players, MAX_PLAYERS);

    for (int i = 0; i < s.playerCount; i++) {
        s.players[i] = from_protocol(su.players[i]);
    }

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
// STARTING MAP to/from protocol
// ============================================================

TCP_Start to_protocol(const Map& m) {
    TCP_Start s {};
    s.height = m.getHeight();
    s.width = m.getWidth();
    for (int h = 0; h < m.getHeight(); h++) {
        for (int w = 0; w < m.getWidth(); w++) {
            s.tiles.push_back(static_cast<uint8_t>(m.getTile(w, h)));
        }
    }
    return s;
}

Map from_protocol(const TCP_Start& s) {
    std::vector<std::vector<TileType>> tiles;
    for (unsigned int h = 0; h < s.height; h++) {
        std::vector<TileType> row;
        for (unsigned int w = 0; w < s.width; w++) {
            row.push_back(static_cast<TileType>(s.tiles[s.width * h + w]));
        }
        tiles.push_back(row);
    }

    return Map(s.width, s.height, tiles);
}

// ============================================================
// LOBBY STATE to/from protocol
// ============================================================

TCP_LobbyState to_protocol(const std::vector<Lobbied_Player>& players) {
    TCP_LobbyState out {};
    out.num_players = players.size();
    for (unsigned int i = 0; i < players.size(); i++) {
        TCP_LobbyPlayer p {};
        p.id = players[i].id;
        p.name = players[i].name;
        p.ready = players[i].ready;
        
        out.players[i] = p;
    }
    return out;
}

void from_protocol(const TCP_LobbyState& state, std::vector<Lobbied_Player>& output) {
    output.clear();
    for (int i = 0; i < state.num_players; i++) {
        Lobbied_Player p {};
        p.id = state.players[i].id;
        p.name = state.players[i].name;
        p.ready = state.players[i].ready;
        output.push_back(p);
    }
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