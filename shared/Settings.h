#ifndef SETTINGS_H
#define SETTINGS_H

#include <algorithm>
#include <cstdint>

constexpr int MAX_PLAYERS = 2;
constexpr int MAX_ORDERS = 2;
constexpr int MAX_STATIONS = 12;

constexpr int DEFAULT_MAP_WIDTH = 10;
constexpr int DEFAULT_MAP_HEIGHT = 8;

constexpr int DEFAULT_COOK_TIME = 5;

constexpr int NAME_LENGTH_LIMIT = 10;

//NETWORKING
//for net-common
constexpr int MAX_TCP_SIZE = 200;
constexpr int MAX_ACCUMULATOR_BUFFER = 3*MAX_TCP_SIZE;
constexpr int MAX_QUEUE_BYTES = 3*MAX_TCP_SIZE;
constexpr int MAX_UDP_SIZE = 256;

//for api
constexpr int MAX_PACKET_SIZE = std::max(MAX_TCP_SIZE, MAX_UDP_SIZE);

//for net-platform
constexpr uint16_t TCP_PORT = 8005;
constexpr uint16_t UDP_PORT = 8006;



#endif