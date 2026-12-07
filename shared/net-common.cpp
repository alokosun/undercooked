#include "net-common.h"
#include "Settings.h"

#include <vector>
#include <iostream>

//builds TCP frame. Order is... 2 length bytes (incl type), type byte, and data
bool build_frame(uint8_t type, const uint8_t* data, size_t len, std::vector<uint8_t>& out) {
  const int packet_len = len + 1;
  if (packet_len + 2 > MAX_TCP_SIZE) return false;
  out.resize(packet_len + 2);
  out[0] = uint8_t(packet_len >> 8);
  out[1] = uint8_t(packet_len);
  out[2] = type;
  for (unsigned int i = 3; i < out.size(); i++) {
    out[i] = data[i-3];
  }
  return true;
}

//adds newly received TCP bytes to internal buffer
void FrameAccumulator::append(const uint8_t* data, size_t len) {
  if (failed || len == 0) return;
  if (buffer.size() + len > MAX_ACCUMULATOR_BUFFER) {
    failed = true;
    return;
  }
  for (unsigned int i = 0; i < len; i++) {
    buffer.push_back(data[i]);
  }
  return;
}

//Extracts next complete message from accumulated data
Status FrameAccumulator::next(Frame& out) {
  if (failed) return Status::Error;
  if (buffer.size() == 0) return Status::NoData;

  if (buffer.size() < 3) return Status::NeedMore;
  
  unsigned int length = (size_t(buffer[0]) << 8) | buffer[1];
  if (length == 0 || length > MAX_TCP_SIZE) return Status::Error;
  if (buffer.size() < length + 2) return Status::NeedMore;

  out.type = buffer[2];
  out.data.assign(buffer.begin() + 3, buffer.begin() + 2 + length);

  buffer.erase(buffer.begin(), buffer.begin() + 2 + length);

  return Status::Frame;
}

//clears accumulated data and error state
void FrameAccumulator::reset() {
  buffer.resize(0);
  failed = false;
  return;
}

bool SendQueue::enqueue(const uint8_t* data, size_t len) {
  if (buffer.size() + len > MAX_QUEUE_BYTES) {
    return false;
  }

  buffer.insert(buffer.end(), data, data + len);
  return true;
}

IoResult SendQueue::flush(Socket& s) {
  IoResult out;
  out.result = Result::Ok;
  while (buffer.size() > 0) {
    IoResult result = tcp_send(s, buffer.data(), buffer.size());
    if (result.result == Result::Ok) {
      out.bytes = result.bytes;
      //remove bytes sent successfully
      buffer.erase(buffer.begin(), buffer.begin() + result.bytes);
    } else if (result.result == Result::WouldBlock) {
      break; //socket buffer full. Try again later
    } else { //closed, reset, or fatal
      return result;
    }
  }

  return out;
}

void SendQueue::reset() {
  buffer.clear();
}

const char* to_string(UdpCheck c) {
  switch (c) {
    case UdpCheck::Ok: return "Ok";
    case UdpCheck::TooSmall: return "TooSmall";
    case UdpCheck::TooLarge: return "TooLarge";
    case UdpCheck::UnknownType: return "UnknownType";
  }
  return "?";
}

//Writes UDP Header
void write_udp_header(Buffer_Writer& w, const UdpType& type) {
  w.u8(uint8_t(type));
}

//basic UDP Error checking and returns type
UdpCheck parse_udp_type(const uint8_t* data, size_t len, UdpType& type_out) {
  //size checks
  if (len < 1) return UdpCheck::TooSmall;
  if (len > MAX_UDP_SIZE) return UdpCheck::TooLarge;

  //check type
  uint8_t type = data[0];
  if (!is_known_udp_type(type)) return UdpCheck::UnknownType;

  type_out = static_cast<UdpType>(type);
  return UdpCheck::Ok;
}