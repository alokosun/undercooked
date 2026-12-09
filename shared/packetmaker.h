//Author: Grace
//Functions that make packets from protocol defined structs
//TODO: make class that will construct and deconstruct packets
//      for various messgaes and handle buffer reading/writing
//encode/decodes will be private, and some kinda public interface will exist

#ifndef PACKETMAKER_H
#define PACKETMAKER_H

#include "protocol.h"
#include "serialization.h"

//BOTH!!

//Ping
void encode(Buffer_Writer& w, const Ping& p);
void decode(Buffer_Reader& r, Ping& p);

//PingReturn
void encode(Buffer_Writer& w, const PingReturn& p);
void decode(Buffer_Reader& r, PingReturn& p);

//TCP

//Hello
void encode(Buffer_Writer& w, const TCP_Hello& h);
void decode(Buffer_Reader& r, TCP_Hello& h);

//Welcome
void encode(Buffer_Writer& w, const TCP_Welcome& m);
void decode(Buffer_Reader& r, TCP_Welcome& m);

//Reject
void encode(Buffer_Writer& w, const TCP_Reject& m);
void decode(Buffer_Reader& r, TCP_Reject& m);

//Lobby Player - member of lobby state
void encode(Buffer_Writer& w, const TCP_LobbyPlayer& p);
void decode(Buffer_Reader& r, TCP_LobbyPlayer& p);

//Lobby State
void encode(Buffer_Writer& w, const TCP_LobbyState& s);
void decode(Buffer_Reader& r, TCP_LobbyState& s);

void encode(Buffer_Writer& w, const TCP_Ready& r);
void decode(Buffer_Reader& r, TCP_Ready& m);

//Start
void encode(Buffer_Writer& w, const TCP_Start& s);
void decode(Buffer_Reader& r, TCP_Start& s);

void encode(Buffer_Writer& w, const TCP_Leave& l);
void decode(Buffer_Reader& r, TCP_Leave& l);

//PlayerLeft
void encode(Buffer_Writer& w, const TCP_PlayerLeft& p);
void decode(Buffer_Reader& r, TCP_PlayerLeft& p);

//UDP

//UDP Registration
void encode(Buffer_Writer& w, const UDP_Registration& R);
void decode(Buffer_Reader& r, UDP_Registration& R);

//UDP RegistrationACK
void encode(Buffer_Writer& w, const UDP_RegistrationACK& R);
void decode(Buffer_Reader& r, UDP_RegistrationACK& R);

//UDP Input Packet
void encode(Buffer_Writer& w, const UDP_InputPacket& i);
void decode(Buffer_Reader& r, UDP_InputPacket& i);

//Snapshot
void encode(Buffer_Writer& w, const UDP_Snapshot& s);
void decode(Buffer_Reader& r, UDP_Snapshot& s);

//Player snapshot - member of Snapshot
void encode(Buffer_Writer& w, const UDP_PlayerSnapshot& s);
void decode (Buffer_Reader& r, UDP_PlayerSnapshot& s);

//Order Snapshot - member of Snapshot
void encode(Buffer_Writer& w, const UDP_OrderSnapshot& s);
void decode(Buffer_Reader& r, UDP_OrderSnapshot& s);

//Station Snapshot - member of Snapshot
void encode(Buffer_Writer& w, const UDP_StationSnapshot& s);
void decode(Buffer_Reader& r, UDP_StationSnapshot& s);

#endif