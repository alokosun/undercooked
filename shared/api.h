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

#include <queue>
#include <map>

struct Connection {
    short ID;
    Socket socket;
    Address address;

    //TCP
    FrameAccumulator frames;
    SendQueue queue;

    //UDP
    std::queue<Datagram> datagrams;
    Address UDP_address;
    bool UDP_registered = false;
};

enum class UDP_ReceiveResult {Received, Discarded, NoData};

const short TCP_ID = -1;
const short UDP_ID = -2;
const short INVALID_ID = -200;
const short BROADCAST = -201;

struct Lobbied_Player {
    short id;
    std::string name;
    bool ready = false;
};

class Network_API {
    public:
        Network_API(bool host);
        void update(std::vector<short>& clients);
        bool is_valid() const {return valid;}

        short TCP_connect_with_client(); //connects to client. Returns client ID.
        bool TCP_connect_to_server(const std::string& hostname);
        bool next_TCP_message(Frame& F, short client_id = INVALID_ID);
        bool send_TCP_Ping(short client_id = INVALID_ID);
        bool send_TCP_PingReturn(short client_id = INVALID_ID);
        bool send_TCP_Hello(const std::string& name);
        bool send_TCP_Welcome(short client_id = INVALID_ID);
        bool send_TCP_Reject(RejectReason reason, short client_id = INVALID_ID);
        bool send_TCP_LobbyState(const std::vector<Lobbied_Player>& lobbied_players, short client_id = INVALID_ID);
        bool send_TCP_Ready();
        bool send_TCP_Start(const Map& m, short client_id = INVALID_ID);
        bool send_TCP_Leave();
        bool send_TCP_PlayerLeft(LeaveReason reason, short id_left, short client_id = INVALID_ID);

        bool next_UDP_message(Datagram& D, short client_id = INVALID_ID);
        bool send_UDP_Ping(short client_id = INVALID_ID);
        bool send_UDP_PingReturn(short client_id = INVALID_ID);
        bool send_UDP_Registration();
        bool send_UDP_RegistrationACK(short client_id = INVALID_ID);
        bool send_UDP_Input(uint8_t flags);
        bool send_UDP_Snapshot(const GameSnapshot& s, short client_id = INVALID_ID);
        
        bool remove_client(LeaveReason reason, short client_id = INVALID_ID);
        bool client_removed(short client_id = INVALID_ID, LeaveReason* reason = nullptr);
        void close();

    private:
        //self sockets
        Connection TCP;
        Connection UDP;
        //client list (for server use) 
        std::vector<Connection> clients;
        std::map<short, LeaveReason> departed_clients;
        Address server;

        bool host;
        short id; //client only
        bool UDP_registered; //client only
        bool valid;

        short id_counter = 0;

        bool TCP_queue(TcpType type, const uint8_t* buffer, size_t len, short client_id = INVALID_ID);
        int receive_TCP_stream(Connection& con); //returns bytes received
        int flush_TCP_queue(Connection& con); //returns bytes sent

        bool UDP_send(UdpType type, const uint8_t* buffer, size_t len, short client_id = INVALID_ID);
        UDP_ReceiveResult UDP_receive(); //Receives a packet and adds it to the correct client's datagrams

        short find_client(short client_id); //returns index of client
        bool remove_client_index(LeaveReason reason, short index);
};

bool interpret_frame(const Frame& frame, void* output);
bool interpret_datagram(const Datagram& D, void* output);

UDP_OrderSnapshot to_protocol (const OrderSnapshot& s);
OrderSnapshot from_protocol (const UDP_OrderSnapshot& su);

UDP_StationSnapshot to_protocol(const StationSnapshot& s);
StationSnapshot from_protocol(const UDP_StationSnapshot& su);

uint8_t player_action_to_flags(PlayerAction action);
void flags_to_player_action(PlayerSnapshot& snapshot, uint8_t flags);

UDP_PlayerSnapshot to_protocol(const PlayerSnapshot& s);
PlayerSnapshot from_protocol (const UDP_PlayerSnapshot& su);

UDP_Snapshot to_protocol(const GameSnapshot& s);
GameSnapshot from_protocol(const UDP_Snapshot& su);

TCP_Start to_protocol(const Map& m);
Map from_protocol(const TCP_Start& s);

TCP_LobbyState to_protocol(const std::vector<Lobbied_Player>& players);
void from_protocol(const TCP_LobbyState& state, std::vector<Lobbied_Player>& output);

uint8_t to_uint8(int i);
uint16_t to_uint16(int i);
int16_t to_int16(float f);

#endif
