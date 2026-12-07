//Author: Grace
//Interface for client/server to network layer/packetmaker
//shit like... send_message. will call packetmaker and then network handler.

#ifndef API_H
#define API_H

#include "protocol.h"
#include "GameSnapshot.h"
#include "packetmaker.h"
#include "serialization.h"
#include "net-common.h"
#include "net-platform.h"
#include "Settings.h"

struct Connection {
    short ID;
    Socket socket;
    Address address;

    FrameAccumulator frames;
    SendQueue queue;
};

const short TCP_ID = -1;
const short UDP_ID = -2;
const short INVALID_ID = -200;
const short BROADCAST = -201;

class Network_API {
    public:
        Network_API(bool host);
        void update(std::vector<int>& clients);
        bool is_valid() const {return valid;}

        short TCP_connect_with_client(); //connects to client. Returns client ID.
        bool TCP_connect_to_server(const std::string& hostname);
        bool next_TCP_message(Frame& F, short client_id = INVALID_ID);

        //TCP MESSAGES
        //pings
        bool send_Ping(short client_id = INVALID_ID);
        bool send_PingReturn(short client_id = INVALID_ID);
        //Lobby joining
        bool send_Hello(const std::string& name); //first message from client to server
        bool send_Welcome(short client_id = INVALID_ID, uint8_t id); //server reply to Hello
        bool send_Reject(short client_id = INVALID_ID, RejectReason reason); //another valid server reply to Hello
        //Lobby handling
        bool send_LobbyState(short client_id = INVALID_ID); //broadcast on every change
        bool send_Ready(bool ready); //client tells server they are ready to play
        bool send_Start(short client_id = INVALID_ID, Map map); //Start Game!! contains map info
        //handle player departure
        bool send_Leave(); //client departure
        bool send_PlayerLeft(short client_id = INVALID_ID); //broadcast that a player has left
        
        //TODO: UDP MESSAGES

        void close();

        //to become private eventually
        int receive_TCP_stream(Connection& con); //returns bytes received
        int flush_TCP_queue(Connection& con); //returns bytes sent
    private:
        //self sockets
        Connection TCP;
        Connection UDP;
        //client list (for server use) 
        std::vector<Connection> clients;
        Address server;

        bool host;
        bool valid;

        //DEBUG
        bool outttt = false;

        bool TCP_queue(TcpType type, const uint8_t* buffer, size_t len, short client_id = INVALID_ID);
        short find_client(short client_id); //returns index of client
};

//uint8_t* broadcast_snapshot(const OrderSnapshot& s);

UDP_OrderSnapshot to_protocol (const OrderSnapshot& s);
OrderSnapshot from_protocol (const UDP_OrderSnapshot& su);

UDP_StationSnapshot to_protocol(const StationSnapshot& s);
StationSnapshot from_protocol(const UDP_StationSnapshot& su);

uint8_t player_action_to_flags(PlayerAction action);
void flags_to_player_action(PlayerSnapshot& snapshot, uint8_t flags);

UDP_PlayerSnapshot to_protocol(const PlayerSnapshot& s);
PlayerSnapshot from_protocol (const UDP_PlayerSnapshot& su);

UDP_Snapshot to_protocol(const GameSnapshot&);
GameSnapshot from_protocol(const UDP_Snapshot& su);

uint8_t to_uint8(int i);
uint16_t to_uint16(int i);
int16_t to_int16(float f);

#endif
