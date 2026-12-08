#include "protocol.h"
#include "packetmaker.h"
#include "api.h"
#include "Map.h"

#include <iostream>

int map_test() {
    Map original = Map();
    std::cout << "Original Map\n" << std::endl;
    original.printMap();

    TCP_Start tcp_original = to_protocol(original);

    size_t len = 200;
    uint8_t buffer[len];
    Buffer_Writer w = Buffer_Writer(buffer, len);
    encode(w, tcp_original);

    std::cout << "map encoded" << std::endl;

    TCP_Start tcp_copy {};
    Buffer_Reader r = Buffer_Reader(buffer, len);
    decode(r, tcp_copy);

    Map copy = from_protocol(tcp_copy);
    std::cout << "Map Copy\n" << std::endl;
    copy.printMap();

}