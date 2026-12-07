#ifndef STRING_HELPERS_CPP
#define STRING_HELPERS_CPP

#include <string>

#include "Item.h"
#include "net-common.h"
#include "protocol.h"

/*
Mildly batshit number of to_string functions. For debugging usage.
*/

std::string to_string(ItemType i);
std::string to_string(ItemState i);
std::string to_string(RecipeType r);
std::string to_string(const PlayerSnapshot& s);
std::string to_string(const StationSnapshot& s);
std::string to_string(const OrderSnapshot& s);
std::string to_string(const GameSnapshot& s);
std::string to_string(const Status& s);

std::string to_string(TcpType t);
std::string to_string(UdpType t);
std::string to_string(RejectReason r);
std::string to_string(LeaveReason r);

#endif