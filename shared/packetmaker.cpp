#include "packetmaker.h"

//PING
void encode(Buffer_Writer& w, const Ping& p) {
    w.u32(p.nonce);
}
void decode(Buffer_Reader& r, Ping& p) {
    p.nonce = r.u32();
}

//PING RETURN
void encode(Buffer_Writer& w, const PingReturn& p) {
    w.u32(p.nonce);
}
void decode(Buffer_Reader& r, PingReturn& p) {
    p.nonce = r.u32();
}

//TCP MESSAGES
//Hello
void encode(Buffer_Writer& w, const TCP_Hello& h) {
    w.u32(h.version);
    w.str(h.name, NAME_LENGTH_LIMIT);
}
void decode(Buffer_Reader& r, TCP_Hello& h) {
    h.version = r.u32();
    r.str(h.name, NAME_LENGTH_LIMIT);
}

//Welcome
void encode(Buffer_Writer& w, const TCP_Welcome& m) {
    w.u8(m.id);
}
void decode(Buffer_Reader& r, TCP_Welcome& m) {
    m.id = r.u8();
}

//Reject
void encode(Buffer_Writer& w, const TCP_Reject& m) {
    w.u8(static_cast<uint8_t>(m.reason));
}
void decode(Buffer_Reader& r, TCP_Reject& m) {
    m.reason = static_cast<RejectReason>(r.u8());
}

//Lobby Player - member of lobby state
void encode(Buffer_Writer& w, const TCP_LobbyPlayer& p) {
    w.u8(p.id);
    w.str(p.name, NAME_LENGTH_LIMIT);
    w.boolean(p.ready);
}
void decode(Buffer_Reader& r, TCP_LobbyPlayer& p) {
    p.id = r.u8();
    r.str(p.name, NAME_LENGTH_LIMIT);
    p.ready = r.boolean();
}

//Lobby State
void encode(Buffer_Writer& w, const TCP_LobbyState& s) {
    w.u8(s.num_players);
    for (unsigned int i = 0; i < s.num_players; i++) {
        encode(w, s.players[i]);
    }
}
void decode(Buffer_Reader& r, TCP_LobbyState& s) {
    s.num_players = r.u8();
    for (unsigned int i = 0; i < s.num_players; i++) {
        s.players[i] = TCP_LobbyPlayer {};
        decode(r, s.players[i]);
    }
}

//Ready
void encode(Buffer_Writer& w, const TCP_Ready& r) {
    w.boolean(r.ready);
}
void decode(Buffer_Reader& r, TCP_Ready& m) {
    m.ready = r.boolean();
}

//Start
void encode(Buffer_Writer& w, const TCP_Start& s) {
    w.u8(s.height);
    w.u8(s.width);
    for (unsigned int i = 0; i < s.tiles.size(); i++) {
        w.u8(s.tiles[i]);
    }
}
void decode(Buffer_Reader& r, TCP_Start& s) {
    s.height = r.u8();
    s.width = r.u8();
    for (unsigned int i = 0; i < s.height * s.width; i++) {
        s.tiles.push_back(r.u8());
    }
}

//Leave
void encode(Buffer_Writer& w, const TCP_Leave& l) {
    return;
}
void decode(Buffer_Reader& r, TCP_Leave& l) {
    return;
}

//PlayerLeft
void encode(Buffer_Writer& w, const TCP_PlayerLeft& p) {
    w.u8(p.id);
    w.u8(static_cast<uint8_t>(p.reason));
}
void decode(Buffer_Reader& r, TCP_PlayerLeft& p) {
    p.id = r.u8();
    p.reason = static_cast<LeaveReason>(r.u8());
}

//UDP MESSAGES

//UDP REGISTRATION
void encode(Buffer_Writer& w, const UDP_Registration& R) {
    w.u8(R.player_id);
}
void decode(Buffer_Reader& r, UDP_Registration& R) {
    R.player_id = r.u8();
}

//UDP RegistrationACK
void encode(Buffer_Writer& w, const UDP_RegistrationACK& R) {
    w.u8(R.player_id);
}
void decode(Buffer_Reader& r, UDP_RegistrationACK& R) {
    R.player_id = r.u8();
}

void encode(Buffer_Writer& w, const UDP_InputPacket& i) {
    w.u8(i.flags);
}
void decode(Buffer_Reader& r, UDP_InputPacket& i) {
    i.flags = r.u8();
}

//GAME SNAPSHOT
void encode (Buffer_Writer& w, const UDP_Snapshot& s) {
    w.u16(s.time_left);
    w.u16(s.score);
    w.u8(s.num_players);
    for (int i = 0; i < s.num_players; i++) {
        encode(w, s.players[i]);
    }
    w.u8(s.num_orders);
    for (int i = 0; i < s.num_orders; i++) {
        encode(w, s.orders[i]);
    }
    w.u8(s.num_stations);
    for (int i = 0; i < s.num_stations; i++) {
        encode(w, s.stations[i]);
    }
}
void decode(Buffer_Reader& r, UDP_Snapshot& s) {
    s.time_left = r.u16();
    s.score = r.u16();

    s.num_players = r.u8();
    for (int i = 0; i < s.num_players; i++) {
        decode(r, s.players[i]);
    }

    s.num_orders = r.u8();
    for (int i = 0; i < s.num_orders; i++) {
        decode(r, s.orders[i]);
    }

    s.num_stations = r.u8();
    for (int i = 0; i < s.num_stations; i++) {
        decode(r, s.stations[i]);
    }
}

//PLAYER SNAPSHOT
void encode(Buffer_Writer& w, const UDP_PlayerSnapshot& s) {
    w.u8(s.id);
    w.i16(s.x);
    w.i16(s.y);
    w.u8(s.facing);
    w.u8(s.held);
    w.u8(s.held_state);
    w.u8(s.held_plate_contents);
    w.u8(s.flags);
    w.u8(s.action_time_tenths);
}
void decode (Buffer_Reader& r, UDP_PlayerSnapshot& s) {
    s.id = r.u8();
    s.x = r.i16();
    s.y = r.i16();
    s.facing = r.u8();
    s.held = r.u8();
    s.held_state = r.u8();
    s.held_plate_contents = r.u8();
    s.flags = r.u8();
    s.action_time_tenths = r.u8();
}

//ORDER SNAPSHOT
void encode(Buffer_Writer& w, const UDP_OrderSnapshot& s) {
    w.u8(s.id);
    w.u8(s.type);
    w.u16(s.time_remaining);
    w.boolean(s.completed);
    w.boolean(s.expired);
}
void decode(Buffer_Reader& r, UDP_OrderSnapshot& s) {
    s.id = r.u8();
    s.type = r.u8();
    s.time_remaining = r.u16();
    s.completed = r.boolean();
    s.expired = r.boolean();
}

//STATION SNAPSHOT
void encode(Buffer_Writer& w, const UDP_StationSnapshot& s) {
    w.u8(s.id);
    w.boolean(s.occupied);
    w.u8(s.item_type);
    w.u8(s.item_state);
    w.u8(s.plate_contents);
    w.u16(s.cooking_time_remaining);
}
void decode(Buffer_Reader& r, UDP_StationSnapshot& s) {
    s.id = r.u8();
    s.occupied = r.boolean();
    s.item_type = r.u8();
    s.item_state = r.u8();
    s.plate_contents = r.u8();
    s.cooking_time_remaining = r.u16();
}