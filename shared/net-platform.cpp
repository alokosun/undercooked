#include "net-platform.h"

#include <cstring>
#include <unistd.h>
#include <iostream>
#include <chrono>
#include <thread>

//error definitions
#ifdef _WIN32 //windows
    #define ERR(name) WSA##name
#else //linux
    #define ERR(name) name
#endif

static int last_err() {
    #ifdef _WIN32 //windows
        return WSAGetLastError();
    #else //linux
        return errno;
    #endif
}

//for tracking of initialization
bool INITIALIZED = false;

//Initialization
//initializes networking subsystem (mostly for Winsock...)
bool platform_init() {
    #ifdef _WIN32
        if (INITIALIZED) return false;
        WSADATA data;
        WSAStartup(MAKEWORD(2, 2), &data);
        INITIALIZED = true;
    #endif
    return true;
}
//closes winsock
void platform_shutdown() {
    #ifdef _WIN32
        if (!INITIALIZED) return;
        WSACleanup();
        INITIALIZED = false;
    #endif
}

//SOCKET MANAGEMENT
//makes ipv4 TCP socket
Socket tcp_create() {
    Socket s = socket(
        AF_INET, //ipv4
        SOCK_STREAM, //TCP socket
        0 //probably flags
    );
    return s;
}

//makes a UDP socket
Socket udp_create() {
    Socket s = socket(
        AF_INET, //ipv4
        SOCK_DGRAM, //datagram based messages
        IPPROTO_UDP //UDP datagrams
    );

    #ifdef _WIN32 //windows specific crap. without this, recvfrom fails via WSAECONNRESET
        if (valid_socket(s)) {
            DWORD bytes = 0;
            BOOL off = FALSE;
            WSAIoctl(
                s, //socket
                SIO_UDP_CONNRESET, //Winsock control code that toggles the setting
                &off, //pointer to BOOL
                sizeof(off), //size of BOOL
                nullptr, //unused
                0, //unused
                &bytes, //reqiured Winsock parameter (it'll be 0)
                nullptr, //unused
                nullptr //unused
            );
        }
    #endif
    
    return s;
}

//assigns IP address and port to a socket
//binds socket to ipv4 on any interface at specified port
bool bind_port(Socket& s, uint16_t port) {
    if (!valid_socket(s)) return false;
    
    //DIFFERENT FOR WINDOWS (probably)
    sockaddr_in sock{};
    sock.sin_family = AF_INET; //ipv4
    sock.sin_port = htons(port); //the port.
    sock.sin_addr.s_addr = INADDR_ANY; //any address/interface

    //removes timeout issues from TCP. ChatGPT generated fix.
    //only include if needed later down the line.
    /*int opt = 1;
    if (setsockopt(
        s,
        SOL_SOCKET,
        SO_REUSEADDR,
        &opt,
        sizeof(opt)
    ) < 0) {
        return false;
    } */

    return (bind(s, (struct sockaddr*)&sock, sizeof(sock)) == 0); //bind
}

//close a socket
void close_socket(Socket& s) { 
    #ifdef _WIN32 //windows
        closesocket(s);
    #else //linux
        close(s);
    #endif
}

//sets socket to be nonblocking or not (according to enable)
//nonblocking = returns operations immediately instead of halting program. Prevents slow client or operation from freezing program.
bool set_nonblocking(Socket& s, bool enable) { //enable true by default
    if (!valid_socket(s)) return false;
    #ifdef _WIN32
        u_long mode;
        if (enable) mode = 1;
        else mode = 0;
        return ioctlsocket(
            s, //socket
            FIONBIO, //change non-blocking mode
            &mode //mode of non-blocking mode (on or off according to enable)
        ) == 0; //return 0 if successful and SOCKET_ERROR otherwise
    #else
        int flags = fcntl(
            s, //socket
            F_GETFL, //get information
            0 //unused for this operation
        );
        if (flags < 0) return false; //failure check

        //O_NONBLOCK = flag that blocks server
        if (enable) flags |= O_NONBLOCK; //bitwise or O_NONBLOCK
        else flags &= ~O_NONBLOCK; //bitwise and with negation of O_NONBLOCK
        return fcntl(
            s, //socket
            F_SETFL, //set information
            flags //self explanatory
        ) == 0;
    #endif
}

//checks multiple sockets to see which are ready to read or write
int poll_sockets(PollItem* items, size_t count, int timeout_ms) {
    if (timeout_ms < 0) timeout_ms = 0; //check for invalid timeout

    fd_set read_fd, //sockets to monitor for readability
        write_fd, //sockets to monitor for writability
        error_fd; //sockets to monitor for errors

    //initialize all three as empty
    FD_ZERO(&read_fd);
    FD_ZERO(&write_fd);
    FD_ZERO(&error_fd);

    Socket maxfd = 0; //highest socket descriptor encountered - 
    //POSIX select() requires first argument to be one greater than the highest monitor descriptor. Ignored by Windows.
    bool any = false;

    //iterate through sockets
    for (unsigned int i = 0; i < count; ++i) {
        PollItem& it = items[i];
        it.can_read = it.can_write = it.error = false; //reset output flags
        if (!valid_socket(it.socket)) continue; //skip invalid sockets
        #ifndef _WIN32 //linux - ensure socket is within size
            if (it.socket >= FD_SETSIZE) {
                std::cerr << "NET: socket fd " << std::to_string(int(it.socket)) << " exceeds select() limit" << std::endl;
                continue;
            }
        #endif

        //add to socket sets
        if (it.want_read) FD_SET(it.socket, &read_fd); //add sockets to monitor for readability
        if (it.want_write) FD_SET(it.socket, &write_fd); //add to sockets to monitor for writability
        FD_SET(it.socket, &error_fd); //add to sockets to monitor for errors

        if (it.socket > maxfd) maxfd = it.socket;
        any = true;
    }

    //return if no sockets
    if (!any) {
        sleep_ms(timeout_ms); //to prevent loop
        return 0;
    }

    //configure timeout for select
    timeval timeout;
    timeout.tv_sec = timeout_ms / 1000; //seconds
    timeout.tv_usec = (timeout_ms % 1000) * 1000; //microseconds

    //poll them sockets
    int result = select(
        static_cast<int>(maxfd + 1), //highest descriptor plus one (ignored on Windows)
        &read_fd, //sockets to monitor for reading
        &write_fd, //sockets to monitor for writing
        &error_fd, //all the sockets to check for errors
        &timeout //timeout configuration
    ); //each set only contains ready sockets. Returns number of ready descriptors

    //error checking
    if (result < 0) {
        Result r = map_error(last_err(), false);
        if (r == Result::WouldBlock) return 0;
        else {
            return -1;
        }
    }

    //iterate through sockets and count ready sockets
    int ready = 0;
    for (unsigned int i = 0; i < count; ++i) {
        PollItem& it = items[i];
        if (!valid_socket(it.socket)) continue;
        #ifndef _WIN32 //Linux check for size pt 2
            if (it.socket >= FD_SETSIZE) continue;
        #endif

        //checks for readiness - nonzero means present in the set
        it.can_read = FD_ISSET(it.socket, &read_fd) != 0;
        it.can_write = FD_ISSET(it.socket, &write_fd) != 0;
        it.error = FD_ISSET(it.socket, &error_fd) != 0;

        if (it.can_read || it.can_write || it.error) ready++;
    }

    return ready; //num ready sockets
}

//TCP COMMUNICAION
//sends bytes through a TCP socket
IoResult tcp_send(Socket& s, const void* data, size_t len) {
    #ifdef _WIN32 //windows
        int bytes_out = send(s, (const char*) data, static_cast<int>(len), 0);
    #else //Linux (oh boi this is a trend)
        //flag MSG_NOSIGNAL prevents process from terminating when sending to a closed socket on Linux
        int bytes_out = static_cast<int>(send(s, data, len, MSG_NOSIGNAL)); //returns num bytes sent
    #endif
    if (bytes_out < 0) return fail_result(false); //error handling
    return IoResult{
        (bytes_out == 0 && len > 0) ? Result::WouldBlock : Result::Ok, //WouldBlock if nothing sent, ok if information sent
        bytes_out //number of bytes successfully sent
    };
}

//receives bytes from a TCP socket
IoResult tcp_recv(Socket& s, void* data, size_t len) {
    #ifdef _WIN32 //windows
        int bytes_received = recv(s, (char*) data, static_cast<int>(len), 0);
    #else //linux
        int bytes_received = static_cast<int>(recv(s, data, len, 0)); //returns num bytes received
    #endif

    if (bytes_received < 0) return fail_result(false); //error handling
    return IoResult {
        (bytes_received == 0 && len > 0) ? Result::Closed : Result::Ok, //closed if no bytes received, ok if bytes received
        bytes_received //number of bytes received
    };
} 

//TCP socket into listen mode. 
//Returns true if successful (connection found), false otherwise
bool listen_on(Socket& s, int backlog) {
    return (valid_socket(s) && listen(s, backlog) == 0);
}

//Accepts TCP connection from listener. Returns client socket and stores client address in peer
Socket accept_client(Socket& listener, Address* peer = nullptr, Result* res = nullptr) {
    sockaddr_in sock;
    SocketLength sock_length = sizeof(sock);
    std::memset(&sock, 0, sizeof(sock)); //initialize sock to 0
    Socket client = accept(
        listener, //listening socket
        reinterpret_cast<sockaddr*>(&sock), //typecast sockaddr_in to sockaddr
        &sock_length //sock length
    );
    //check for bad Socket
    if (client == BAD_SOCKET) {
        //return relevant error if requested
        if (res) *res = map_error(last_err(), false); //but actually go fetch an error
        return Socket{};
    }
    //return address if requested
    if (peer) *peer = sockaddr_to_Address(sock);
    //return result if requested
    if (res) *res = Result::Ok;

    return client;
}

//initiates TCP connection to remote address
IoResult connect_to(Socket& s, const Address& addr) {
    sockaddr_in sock = Address_to_sockaddr(addr);
    if (connect(
        s, //socket
        reinterpret_cast<sockaddr*>(&sock), //type cast to sockaddr
        sizeof(sock) //size of sockaddr_in
    ) != 0) {
        return fail_result(false);
    }

    return IoResult {Result::Ok};
}

//UDP COMMUNICATION
//sends UDP datagram to address/port
IoResult udp_send(Socket& s, const Address& address, const uint8_t* buffer, size_t len) {
    sockaddr_in sock = Address_to_sockaddr(address);
    #if _WIN32
            int bytes_sent = static_cast<int>(sendto(
            s, //socket 
            reinterpret_cast<const char*>(buffer), //data
            static_cast<int>(len), //length of data
            0, //flags. Hint: there are none
            reinterpret_cast<sockaddr*>(&sock), //sockaddr
            sizeof(sock) //size of sockaddr
        )); //returns number of bytes sent
    #else //linux
        int bytes_sent = static_cast<int>(sendto(
            s, //socket 
            buffer, //data
            static_cast<int>(len), //length of data
            0, //flags. Hint: there are none
            reinterpret_cast<sockaddr*>(&sock), //sockaddr
            sizeof(sock) //size of sockaddr
        )); //returns number of bytes sent
    #endif
    if (bytes_sent < 0) return fail_result(true); //fail condition

    //package into IoResult
    IoResult r {};
    r.result = Result::Ok;
    r.bytes = bytes_sent;
    return r;
}

//receives UDP datagram and identifies sender
IoResult udp_recv(Socket& s, uint8_t* buffer, size_t len, Address* address) {
    sockaddr_in sock;
    SocketLength sock_len = sizeof(sock);
    std::memset(&sock, 0, sizeof(sock)); //initializes memory to 0
    #if _WIN32
        int bytes_received = static_cast<int>(recvfrom(
            s, // socket
            reinterpret_cast<char*>(buffer), //data
            static_cast<int>(len), //data length
            0, //flag
            reinterpret_cast<sockaddr*>(&sock), //sockaddr
            &sock_len //length
        )); //returns bytes received
        #else
        int bytes_received = static_cast<int>(recvfrom(
            s, // socket
            buffer, //data
            static_cast<int>(len), //data length
            0, //flag
            reinterpret_cast<sockaddr*>(&sock), //sockaddr
            &sock_len //length
        )); //returns bytes received
    #endif

    if (bytes_received < 0) return fail_result(true); //fail condition
    if (address) *address = sockaddr_to_Address(sock); //convert address if there is one

    //package result
    IoResult r;
    r.result = Result::Ok;
    r.bytes = bytes_received;
    return r;
}

//UTILITIES
//resolves hostname to ip address using inbuilt mDNS
bool resolve(const std::string& host, uint16_t port, Address& out) {
    addrinfo input {};
    input.ai_family = AF_INET; //ipv4
    input.ai_socktype = 0; //UDP or TCP

    addrinfo* result = nullptr;
    
    int status = getaddrinfo(host.c_str(), nullptr, &input, &result);
    // if failure, try adding a .local
    if (status != 0 || result == nullptr) {
        //error report
        std::cerr << "Failed to resolve hostname: " << host
                  << "\nError code: " << status
                  << "\nError: " << gai_strerror(status)
                  << std::endl;

        //free result if needed
        if (result != nullptr) {
            freeaddrinfo(result);
            result = nullptr;
        }
        
        //try again with .local
        status = getaddrinfo((host + ".local").c_str(), nullptr, &input, &result);
    }

    //handle failure:
    if (status != 0 || result == nullptr) {
        std::cerr << "Failed to resolve hostname: " << host << ".local"
                    << "\nError code: " << status
                    << "\nError: " << gai_strerror(status)
                    << std::endl;

        if (result != nullptr) freeaddrinfo(result);
        return false;
    }

    //handle success
    out = sockaddr_to_Address(*(reinterpret_cast<sockaddr_in*>(result->ai_addr)));
    out.port = port;
    freeaddrinfo(result);
    return true;
}

//converts from Address to properly formatted string. 
//generated by Claude
std::string Address::to_string() const {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%u.%u.%u.%u:%u", unsigned((ip >> 24) & 255), unsigned((ip >> 16) & 255),
                    unsigned((ip >> 8) & 255), unsigned(ip & 255), unsigned(port));
    return buf;
}

//converts from address (host byte order) to sockaddr (network byte order)
//generated by Claude
sockaddr_in Address_to_sockaddr(const Address& a) {
  sockaddr_in sock;
  std::memset(&sock, 0, sizeof(sock)); //initialize sockaddr to 0
  sock.sin_family = AF_INET; //ipv4
  sock.sin_port = htons(a.port); //assign port
  sock.sin_addr.s_addr = htonl(a.ip); //assign ip address
  return sock;
}

//converts from sockaddr (network byte order) to Address (host byte order)
//generated by Claude
Address sockaddr_to_Address(const sockaddr_in& sock) {
  Address a;
  a.ip = ntohl(sock.sin_addr.s_addr); //extract sockaddr address
  a.port = ntohs(sock.sin_port); //extract sockaddr port
  return a;
}

// Translate an OS error into a normalized category. `udp` selects datagram semantics,
// where "connection reset/refused" style errors are harmless noise.
//generated by Claude
Result map_error(int e, bool udp) {
    if (e == ERR(EWOULDBLOCK) || e == ERR(EINTR) || e == ERR(EINPROGRESS)) return Result::WouldBlock;

    #ifndef _WIN32 //linux only
        if (e == EAGAIN) return Result::WouldBlock;
    #endif

    if (udp) {
        if (e == ERR(ECONNRESET) || e == ERR(ECONNREFUSED) || e == ERR(EMSGSIZE) || e == ERR(ENETUNREACH) ||
            e == ERR(EHOSTUNREACH) || e == ERR(ENETRESET)) {
            return Result::Ignorable;
        }
        return Result::Fatal;
    }

    if (e == ERR(ECONNRESET) || e == ERR(ECONNABORTED) || e == ERR(ETIMEDOUT) || e == ERR(ENETRESET) ||
      e == ERR(ENETUNREACH) || e == ERR(EHOSTUNREACH) || e == ERR(ECONNREFUSED)) {
        return Result::Reset;
    }
    #ifndef _WIN32 //linux only
        if (e == EPIPE) return Result::Reset;
    #endif
    return Result::Fatal;
}

//IoResult from last OS error
//generated by Claude
IoResult fail_result(bool udp) {
  IoResult r;
  r.os_error = last_err();
  r.result = map_error(r.os_error, udp);
  return r;
}

void sleep_ms(int ms) {
  if (ms > 0) std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}
