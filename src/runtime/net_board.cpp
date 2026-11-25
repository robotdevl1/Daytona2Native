// The network board (net_board.h). Written from the game's side of it
// (dayto2pe's code: the routines at 0x12DA4-0x12F60, the self test at
// 0x18714, the link start at 0x93DB8) and Supermodel's description of the
// board's behaviour; the link between the PCs is this port's own.
#include "net_board.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <thread>
#include <vector>

#include "game_set.h"

extern std::atomic<bool> g_quit;    // runtime.h (not included: it brings windows.h)

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
using Socket = SOCKET;
constexpr Socket kNoSocket = INVALID_SOCKET;
static void close_socket(Socket s) { closesocket(s); }
static int poll_sockets(pollfd* p, unsigned n, int ms) { return WSAPoll(p, n, ms); }
static void set_nonblocking(Socket s) { u_long on = 1; ioctlsocket(s, FIONBIO, &on); }
static bool would_block() { return WSAGetLastError() == WSAEWOULDBLOCK; }
#else
#include <arpa/inet.h>
#include <cerrno>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
using Socket = int;
constexpr Socket kNoSocket = -1;
static void close_socket(Socket s) { close(s); }
static int poll_sockets(pollfd* p, unsigned n, int ms) { return poll(p, n, ms); }
static void set_nonblocking(Socket s) { fcntl(s, F_SETFL, fcntl(s, F_GETFL) | O_NONBLOCK); }
static bool would_block() { return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINPROGRESS; }
#endif

namespace {

uint64_t g_frame = 0;   // the game's frame (net_board_frame), for the log

// ---- The link between the PCs: messages over TCP ----
// A message: its type (4 letters), the payload's length (little-endian), the
// payload. HELLO (joining, once its game has started the link): the version,
// the game set and the block size; WELCOME (the master, when all are in):
// the cabinet's number and how many there are; DATA (joining, every frame):
// its block; RING (the master, every frame): the blocks the cabinet's ring
// would have passed on to it; SETS (the master, after WELCOME and whenever
// they change, before that frame's RING): the game settings all share; BYE:
// leaving
constexpr uint32_t kVersion = 2;
constexpr int kFrameTimeoutMs = 30000;   // a frame waited for this long: the link is broken

uint32_t tag(const char (&s)[5]) { return uint32_t(s[0]) | s[1] << 8 | s[2] << 16 | uint32_t(s[3]) << 24; }

struct Peer {
    Socket s = kNoSocket;
    std::vector<uint8_t> in;   // received, not yet taken
    bool hello = false;        // (the master's view of a joining PC)
    bool closed = false;

    bool send(uint32_t type, const void* data, size_t n) {
        if (s == kNoSocket || closed) return false;
        std::vector<uint8_t> m(8 + n);
        uint32_t len = uint32_t(n);
        for (int i = 0; i < 4; i++) m[i] = uint8_t(type >> (8 * i)), m[4 + i] = uint8_t(len >> (8 * i));
        if (n) memcpy(m.data() + 8, data, n);
        size_t done = 0;
        while (done < m.size()) {
            int r = int(::send(s, reinterpret_cast<const char*>(m.data() + done), int(m.size() - done), 0));
            if (r > 0) { done += size_t(r); continue; }
            if (r < 0 && would_block()) {
                pollfd p{s, POLLOUT, 0};
                poll_sockets(&p, 1, 100);
                if (g_quit) return false;
                continue;
            }
            closed = true;
            return false;
        }
        return true;
    }
    // A whole message, waiting up to `ms` (0: only what has arrived)
    bool receive(uint32_t& type, std::vector<uint8_t>& payload, int ms) {
        auto until = std::chrono::steady_clock::now() + std::chrono::milliseconds(ms);
        for (;;) {
            if (in.size() >= 8) {
                uint32_t len = uint32_t(in[4]) | in[5] << 8 | in[6] << 16 | uint32_t(in[7]) << 24;
                if (in.size() >= 8 + size_t(len)) {
                    type = uint32_t(in[0]) | in[1] << 8 | in[2] << 16 | uint32_t(in[3]) << 24;
                    payload.assign(in.begin() + 8, in.begin() + 8 + len);
                    in.erase(in.begin(), in.begin() + 8 + len);
                    return true;
                }
            }
            if (s == kNoSocket || closed) return false;
            int left = int(std::chrono::duration_cast<std::chrono::milliseconds>(until -
                                                                                   std::chrono::steady_clock::now()).count());
            pollfd p{s, POLLIN, 0};
            if (poll_sockets(&p, 1, std::clamp(left, 0, 100)) > 0) {
                uint8_t buf[16384];
                int r = int(::recv(s, reinterpret_cast<char*>(buf), sizeof buf, 0));
                if (r > 0) in.insert(in.end(), buf, buf + r);
                else if (r == 0 || !would_block()) closed = true;
                continue;
            }
            if (left <= 0 || g_quit) return false;
        }
    }
    void close() {
        if (s != kNoSocket) close_socket(s);
        s = kNoSocket;
        closed = true;
    }
};

void tune(Socket s) {
    int one = 1;
    setsockopt(s, IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<const char*>(&one), sizeof one);
    set_nonblocking(s);
}

// ---- Finding the master on the network (joining with "auto") ----
// UDP on the link's port number: a joining PC broadcasts kFindAsk; the
// master answers to the asker kFindReply, the link version (4 bytes LE), the
// game set (16 bytes) and its TCP port (2 bytes LE). Only a master of the
// same game and version is taken (another would turn the PC away anyway)
constexpr char kFindAsk[] = "D2LINK?";
constexpr char kFindReply[] = "D2LINK!";
constexpr size_t kFindReplySize = 8 + 4 + 16 + 2;

// This PC's interfaces: their IPv4 address and broadcast address (0 if none),
// leaving out the loopback and the bridges of containers and virtual machines
struct Interface4 {
    in_addr addr{}, broadcast{};
};
std::vector<Interface4> interfaces4() {
    std::vector<Interface4> out;
#ifdef _WIN32
    char host[256] = {};
    addrinfo hints{}, *res = nullptr;
    hints.ai_family = AF_INET;
    if (gethostname(host, sizeof host) == 0 && getaddrinfo(host, nullptr, &hints, &res) == 0) {
        for (addrinfo* r = res; r; r = r->ai_next) {
            Interface4 i;
            i.addr = reinterpret_cast<const sockaddr_in*>(r->ai_addr)->sin_addr;
            if ((ntohl(i.addr.s_addr) >> 24) != 127) out.push_back(i);
        }
        freeaddrinfo(res);
    }
#else
    ifaddrs* list = nullptr;
    if (getifaddrs(&list) != 0) return out;
    for (ifaddrs* i = list; i; i = i->ifa_next) {
        if (!i->ifa_addr || i->ifa_addr->sa_family != AF_INET) continue;
        if (!(i->ifa_flags & IFF_UP) || (i->ifa_flags & IFF_LOOPBACK)) continue;
        std::string name = i->ifa_name ? i->ifa_name : "";
        if (name.rfind("docker", 0) == 0 || name.rfind("br-", 0) == 0 || name.rfind("virbr", 0) == 0 ||
            name.rfind("veth", 0) == 0)
            continue;
        Interface4 f;
        f.addr = reinterpret_cast<const sockaddr_in*>(i->ifa_addr)->sin_addr;
        if ((i->ifa_flags & IFF_BROADCAST) && i->ifa_broadaddr && i->ifa_broadaddr->sa_family == AF_INET)
            f.broadcast = reinterpret_cast<const sockaddr_in*>(i->ifa_broadaddr)->sin_addr;
        out.push_back(f);
    }
    freeifaddrs(list);
#endif
    return out;
}

// One round of asking (about `ms`): the address of the first master of this
// game and version that answers ("" none), its TCP port in `found_port`
std::string find_master(int port, int ms, int& found_port, const std::atomic<bool>& stopping) {
    Socket s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s == kNoSocket) return "";
    int one = 1;
    setsockopt(s, SOL_SOCKET, SO_BROADCAST, reinterpret_cast<const char*>(&one), sizeof one);
    std::vector<in_addr> to;
    in_addr all{};
    all.s_addr = htonl(INADDR_BROADCAST);
    to.push_back(all);
    for (const Interface4& i : interfaces4())
        if (i.broadcast.s_addr) to.push_back(i.broadcast);
    in_addr self{};
    self.s_addr = htonl(INADDR_LOOPBACK);   // (two copies on one PC)
    to.push_back(self);
    for (const in_addr& a : to) {
        sockaddr_in d{};
        d.sin_family = AF_INET;
        d.sin_port = htons(uint16_t(port));
        d.sin_addr = a;
        sendto(s, kFindAsk, int(sizeof kFindAsk - 1), 0, reinterpret_cast<sockaddr*>(&d), sizeof d);
    }
    std::string found;
    auto until = std::chrono::steady_clock::now() + std::chrono::milliseconds(ms);
    while (found.empty() && !stopping && !g_quit) {
        int left = int(std::chrono::duration_cast<std::chrono::milliseconds>(until - std::chrono::steady_clock::now()).count());
        if (left <= 0) break;
        pollfd p{s, POLLIN, 0};
        if (poll_sockets(&p, 1, std::min(left, 100)) <= 0) continue;
        uint8_t m[64];
        sockaddr_in from{};
        socklen_t len = sizeof from;
        int r = int(recvfrom(s, reinterpret_cast<char*>(m), sizeof m, 0, reinterpret_cast<sockaddr*>(&from), &len));
        if (r < int(kFindReplySize) || memcmp(m, kFindReply, 7) != 0) continue;
        uint32_t version = m[8] | m[9] << 8 | m[10] << 16 | uint32_t(m[11]) << 24;
        std::string set(reinterpret_cast<const char*>(m + 12), strnlen(reinterpret_cast<const char*>(m + 12), 16));
        if (version != kVersion || set != D2_SET) continue;
        found_port = m[28] | m[29] << 8;
        char name[INET_ADDRSTRLEN] = {};
        inet_ntop(AF_INET, &from.sin_addr, name, sizeof name);
        found = name;
    }
    close_socket(s);
    return found;
}

// ---- The board ----
enum class State { start, init, testing, ready, error };

struct Board {
    LinkConfig config;
    bool attached = false;

    // Shared memory: two 64 KB banks, the game sees one (`shown`) while the
    // board fills the other; they change places every frame. Bytes as the
    // board's 68000 sees them: the game's byte at A is at A ^ 2
    std::vector<uint8_t> banks = std::vector<uint8_t>(0x20000);
    int shown = 1;
    uint8_t* board_bank() { return banks.data() + (shown ^ 1) * 0x10000; }
    uint8_t* game_bank() { return banks.data() + shown * 0x10000; }

    // The program memory: a 16-bit word in each 32-bit word of the bus
    std::vector<uint16_t> program = std::vector<uint16_t>(0x8000);

    // Registers (the game's offset / 2): 0x00 the interrupt acknowledge,
    // 0x88 and 0x8A the status words, 0xC0 the 68000 running
    uint16_t irq_ack = 0, status0 = 0, status1 = 0;
    bool running = false;

    State state = State::start;
    int index = 0, nodes = 1;   // this cabinet's number, how many in all
    unsigned block = 0;         // each cabinet's block, bytes
    uint16_t counter = 0;

    // The link
    Socket listener = kNoSocket;
    std::vector<Peer> peers;   // the master: the joining PCs, in their order; joining: the master
    std::thread connector;     // joining: connects in the background
    std::thread answerer;      // the master: answers the joining PCs looking for it (answer_loop)
    std::mutex found_mutex;
    std::string found;         // joining with "auto": the master found
    std::atomic<Socket> connected{kNoSocket};
    std::atomic<bool> stopping{false};
    bool hello_sent = false;
    bool reported_wait = false;

    // The shared game settings: the master's own and what it last sent; a
    // joining PC's copy of the master's
    std::vector<uint8_t> shared_own, shared_sent, shared_master;
    bool have_shared = false;

    void send_shared() {   // the master
        if (shared_own.empty() || shared_own == shared_sent) return;
        for (Peer& p : peers) p.send(tag("SETS"), shared_own.data(), shared_own.size());
        shared_sent = shared_own;
    }

    // The game's link settings, from the program memory (0x12DA4 writes them)
    bool game_is_master() const { return program[0x200] == 0; }
    unsigned game_block() const { return program[0x202]; }
    unsigned game_area() const { return program[0x201]; }

    void put16le(uint8_t* bank, unsigned off, uint16_t v) { bank[off] = uint8_t(v), bank[off + 1] = uint8_t(v >> 8); }
    void put16be(uint8_t* bank, unsigned off, uint16_t v) { bank[off] = uint8_t(v >> 8), bank[off + 1] = uint8_t(v); }

    void fail(const char* why) {
        printf("[link] %s\n", why);
        state = State::error;
        status1 = 0x40;   // the game's "link broken"
        for (Peer& p : peers) p.send(tag("BYE!"), nullptr, 0);
    }

    // Both ends know who is who: the board's answer to the game
    void configure(int my_index, int count) {
        index = my_index;
        nodes = count;
        block = game_block();
        int others = nodes - 1;
        status0 = 0;
        status1 = uint16_t(0x2021 + others * 0x20 + index);   // 0x2000 linked, (others + 1) << 5, index + 1
        uint8_t* b = board_bank();
        put16le(b, 0x0, program[0x200]);
        put16le(b, 0x2, uint16_t(others));
        put16le(b, 0x4, uint16_t(index));
        put16be(b, 0x6, 0);
        put16be(b, 0x8, uint16_t(0x100 + block));
        put16be(b, 0xA, uint16_t(game_area() - block - 1));
        put16be(b, 0xC, 0x100);
        put16be(b, 0xE, uint16_t(game_area() - block + 0x200));
        counter = 0;
        state = State::ready;
        printf("[link] linked: cabinet %d of %d, %u-byte blocks (frame %llu)\n", index + 1, nodes, block,
               (unsigned long long)g_frame);
    }

    void host_accept() {
        if (listener == kNoSocket) return;
        for (;;) {
            sockaddr_storage from{};
            socklen_t len = sizeof from;
            Socket s = accept(listener, reinterpret_cast<sockaddr*>(&from), &len);
            if (s == kNoSocket) return;
            tune(s);
            char name[64] = "?";
            if (from.ss_family == AF_INET)
                inet_ntop(AF_INET, &reinterpret_cast<sockaddr_in*>(&from)->sin_addr, name, sizeof name);
            if (int(peers.size()) + 1 >= config.nodes) {
                printf("[link] %s turned away: %d cabinets already\n", name, config.nodes);
                Peer p{s};
                p.send(tag("FULL"), nullptr, 0);
                p.close();
                continue;
            }
            printf("[link] %s connected\n", name);
            peers.push_back(Peer{s});
        }
    }

    // The master, while its game waits for the link: collects the HELLOs, and
    // with everyone in, numbers them
    void host_testing() {
        host_accept();
        uint32_t type;
        std::vector<uint8_t> m;
        for (Peer& p : peers)
            while (!p.closed && p.receive(type, m, 0)) {
                if (type == tag("HELO") && m.size() >= 24) {
                    uint32_t version = m[0] | m[1] << 8 | m[2] << 16 | uint32_t(m[3]) << 24;
                    std::string set(reinterpret_cast<const char*>(m.data() + 8), strnlen(reinterpret_cast<const char*>(m.data() + 8), 16));
                    if (version != kVersion || set != D2_SET) {
                        printf("[link] turned away: %s version %u (this is %s version %u)\n", set.c_str(), version,
                               D2_SET, kVersion);
                        p.send(tag("DIFF"), nullptr, 0);
                        p.close();
                    } else
                        p.hello = true;
                } else if (type == tag("BYE!"))
                    p.close();
            }
        peers.erase(std::remove_if(peers.begin(), peers.end(), [](Peer& p) {
                        if (p.closed) printf("[link] a cabinet left\n");
                        return p.closed;
                    }),
                    peers.end());
        int ready = int(std::count_if(peers.begin(), peers.end(), [](const Peer& p) { return p.hello; }));
        if (ready + 1 < config.nodes) {
            if (!reported_wait) {
                printf("[link] master: waiting for %d more cabinet(s) on port %d\n", config.nodes - 1 - ready,
                       config.port);
                reported_wait = true;
            }
            return;
        }
        for (size_t i = 0; i < peers.size(); i++) {
            uint8_t w[8] = {uint8_t(i + 1), uint8_t(config.nodes)};
            peers[i].send(tag("WELC"), w, sizeof w);
        }
        shared_sent.clear();
        send_shared();
        configure(0, config.nodes);
    }

    void join_testing() {
        if (peers.empty()) {
            Socket s = connected.exchange(kNoSocket);
            if (s == kNoSocket) {
                if (!reported_wait) {
                    printf("[link] joining %s:%d: waiting for the master\n", config.address.c_str(), config.port);
                    reported_wait = true;
                }
                return;
            }
            peers.push_back(Peer{s});
            printf("[link] connected to the master\n");
        }
        Peer& master = peers[0];
        if (!hello_sent) {
            uint8_t h[24] = {};
            for (int i = 0; i < 4; i++) h[i] = uint8_t(kVersion >> (8 * i));
            h[4] = uint8_t(game_block()), h[5] = uint8_t(game_block() >> 8);
            strncpy(reinterpret_cast<char*>(h + 8), D2_SET, 15);
            master.send(tag("HELO"), h, sizeof h);
            hello_sent = true;
        }
        uint32_t type;
        std::vector<uint8_t> m;
        while (master.receive(type, m, 0)) {
            if (type == tag("WELC") && m.size() >= 2) {
                configure(m[0], m[1]);
                return;
            }
            if (type == tag("FULL")) return fail("the master has all its cabinets");
            if (type == tag("DIFF")) return fail("the master runs another game or version");
            if (type == tag("BYE!")) return fail("the master left");
        }
        if (master.closed) fail("the master closed the link");
    }

    // Every frame, linked: the blocks go round. Cabinet c's block k (1..n) is
    // cabinet (c - k)'s own block: the ring passes each on to the next one,
    // so k = n is its own coming back
    void exchange() {
        uint8_t* b = board_bank();
        counter++;
        put16be(b, 0x6, counter);
        const size_t n = size_t(nodes);
        uint32_t type;
        std::vector<uint8_t> m;
        if (config.host) {
            send_shared();
            std::vector<std::vector<uint8_t>> own(n);
            own[0].assign(b + 0x100, b + 0x100 + block);
            for (size_t i = 0; i < peers.size(); i++) {
                type = 0;
                if (!peers[i].receive(type, m, kFrameTimeoutMs) || type != tag("DATA") || m.size() != block)
                    return fail(type == tag("BYE!") || peers[i].closed ? "a cabinet left" : "a cabinet stopped answering");
                own[i + 1] = m;
            }
            std::vector<uint8_t> ring(n * block);
            for (size_t c = 0; c < n; c++) {
                for (size_t k = 1; k <= n; k++)
                    memcpy(ring.data() + (k - 1) * block, own[(c + n - k % n) % n].data(), block);
                if (c == 0)
                    memcpy(b + 0x100 + block, ring.data(), ring.size());
                else
                    peers[c - 1].send(tag("RING"), ring.data(), ring.size());
            }
        } else {
            Peer& master = peers[0];
            master.send(tag("DATA"), b + 0x100, block);
            type = 0;
            bool got;
            while ((got = master.receive(type, m, kFrameTimeoutMs)) && type == tag("SETS")) {
                shared_master = m;
                have_shared = true;
            }
            if (!got || type != tag("RING") || m.size() != n * block)
                return fail(type == tag("BYE!") || master.closed ? "the master left" : "the master stopped answering");
            memcpy(b + 0x100 + block, m.data(), m.size());
        }
        shown ^= 1;
    }

    void frame() {
        if (!attached || !running) return;
        switch (state) {
        case State::start:
            status0 = 0;
            status1 = 0xE000;
            std::fill(banks.begin(), banks.end(), 0);
            state = State::init;
            break;
        case State::init:   // the game's commands (0x186D0): acknowledged, and all succeed
            if (status0 & 0x8000) {
                irq_ack |= 1;
                if (status0 == 0xF000) {   // command 7: start the link
                    status1 = 0;
                    put16be(board_bank(), 0x72, 1);
                    state = State::testing;
                    hello_sent = reported_wait = false;
                    if (game_is_master() != config.host)
                        printf("[link] the game's LINK ID is %s, the link's role %s\n",
                               game_is_master() ? "MASTER" : "SLAVE", config.host ? "master" : "joining");
                }
                status0 = 0;
            }
            break;
        case State::testing:
            status0++;   // the game takes a still status as a dead board (0x93F04)
            if (config.host) host_testing();
            else join_testing();
            break;
        case State::ready:
            exchange();
            break;
        case State::error:
            break;
        }
    }

    void reset() {
        if (state == State::ready)
            for (Peer& p : peers) p.send(tag("BYE!"), nullptr, 0);
        running = false;
        state = State::start;
    }

    bool listen_on(int port) {
        listener = socket(AF_INET, SOCK_STREAM, 0);
        if (listener == kNoSocket) return false;
        int one = 1;
        setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&one), sizeof one);
        sockaddr_in a{};
        a.sin_family = AF_INET;
        a.sin_port = htons(uint16_t(port));
        a.sin_addr.s_addr = htonl(INADDR_ANY);
        if (bind(listener, reinterpret_cast<sockaddr*>(&a), sizeof a) != 0 || ::listen(listener, 8) != 0) {
            close_socket(listener);
            listener = kNoSocket;
            return false;
        }
        set_nonblocking(listener);
        return true;
    }

    // The master: answers kFindAsk on the link's port (UDP) until the end
    void answer_loop() {
        Socket s = socket(AF_INET, SOCK_DGRAM, 0);
        if (s == kNoSocket) return;
        int one = 1;
        setsockopt(s, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&one), sizeof one);
        sockaddr_in a{};
        a.sin_family = AF_INET;
        a.sin_port = htons(uint16_t(config.port));
        a.sin_addr.s_addr = htonl(INADDR_ANY);
        if (bind(s, reinterpret_cast<sockaddr*>(&a), sizeof a) != 0) {
            printf("[link] cannot answer on UDP port %d: the others must type this PC's address\n", config.port);
            close_socket(s);
            return;
        }
        uint8_t reply[kFindReplySize] = {};
        memcpy(reply, kFindReply, 7);
        for (int i = 0; i < 4; i++) reply[8 + i] = uint8_t(kVersion >> (8 * i));
        strncpy(reinterpret_cast<char*>(reply + 12), D2_SET, 16);
        reply[28] = uint8_t(config.port), reply[29] = uint8_t(config.port >> 8);
        while (!stopping && !g_quit) {
            pollfd p{s, POLLIN, 0};
            if (poll_sockets(&p, 1, 100) <= 0) continue;
            char m[64];
            sockaddr_in from{};
            socklen_t len = sizeof from;
            int r = int(recvfrom(s, m, sizeof m, 0, reinterpret_cast<sockaddr*>(&from), &len));
            if (r >= int(sizeof kFindAsk - 1) && memcmp(m, kFindAsk, sizeof kFindAsk - 1) == 0)
                sendto(s, reinterpret_cast<const char*>(reply), int(sizeof reply), 0, reinterpret_cast<sockaddr*>(&from), len);
        }
        close_socket(s);
    }

    // Joining: tries the master every half second until it answers (with
    // "auto", asks the network for it first, every round)
    void connect_loop() {
        bool find = config.address == "auto";
        while (!stopping) {
            std::string address = config.address;
            int tcp_port = config.port;
            if (find) {
                address = find_master(config.port, 500, tcp_port, stopping);
                {
                    std::lock_guard<std::mutex> lock(found_mutex);
                    if (address != found && !address.empty()) printf("[link] found the master at %s:%d\n", address.c_str(), tcp_port);
                    found = address;
                }
                if (address.empty()) continue;
            }
            addrinfo hints{}, *res = nullptr;
            hints.ai_family = AF_INET;
            hints.ai_socktype = SOCK_STREAM;
            std::string port = std::to_string(tcp_port);
            if (getaddrinfo(address.c_str(), port.c_str(), &hints, &res) == 0 && res) {
                Socket s = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
                if (s != kNoSocket && ::connect(s, res->ai_addr, socklen_t(res->ai_addrlen)) == 0) {
                    freeaddrinfo(res);
                    tune(s);
                    connected = s;
                    return;
                }
                if (s != kNoSocket) close_socket(s);
                freeaddrinfo(res);
            }
            for (int i = 0; i < 5 && !stopping; i++) std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    }
};

Board g_board;

}  // namespace

void net_board_start(const LinkConfig& config) {
#ifdef _WIN32
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
#endif
    g_board.config = config;
    g_board.config.nodes = std::clamp(config.nodes, 2, 8);
    g_board.attached = true;
    if (config.host) {
        if (!g_board.listen_on(config.port))
            printf("[link] cannot listen on port %d (another program on it?)\n", config.port);
        else
            printf("[link] master: %d cabinets, listening on port %d\n", g_board.config.nodes, config.port);
        g_board.answerer = std::thread([] { g_board.answer_loop(); });
    } else {
        if (config.address == "auto") printf("[link] joining: looking for the master (UDP port %d)\n", config.port);
        else printf("[link] joining %s:%d\n", config.address.c_str(), config.port);
        g_board.connector = std::thread([] { g_board.connect_loop(); });
    }
}

bool net_board_attached() { return g_board.attached; }

std::string net_board_host_found() {
    std::lock_guard<std::mutex> lock(g_board.found_mutex);
    return g_board.found;
}

bool net_board_linked() { return g_board.state == State::ready; }

int net_board_cabinet() { return g_board.state == State::ready ? g_board.index : -1; }

void net_board_set_shared(const std::vector<uint8_t>& settings) { g_board.shared_own = settings; }

bool net_board_shared(std::vector<uint8_t>& settings) {
    if (!g_board.have_shared) return false;
    settings = g_board.shared_master;
    return true;
}

int net_board_link_id() { return !g_board.attached ? 0 : g_board.config.host ? 1 : 2; }

// The bus. Shared memory: bytes (the game's byte A is the board's A ^ 2).
// Registers and program memory: 32-bit words carrying 16 bits, which the
// game reads and writes byte-reversed (lwbrx / stwbrx): its value is in the
// word's first two bytes, low byte first
namespace {
enum class Area { shared, registers, program, none };
Area area(uint32_t a) {
    switch ((a >> 16) & 3) {
    case 0: return Area::shared;
    case 1: return (a & 0xFFFF) < 0x200 ? Area::registers : Area::none;
    default: return Area::program;
    }
}
uint16_t register_read(unsigned reg) {
    if (!g_board.running) return 0;
    switch (reg) {
    case 0x00: return g_board.irq_ack;
    case 0x88: return g_board.status0;
    case 0x8A: return g_board.status1;
    default: return 0;
    }
}
void register_write(unsigned reg, uint16_t v) {
    switch (reg) {
    case 0x00: g_board.irq_ack = v; break;
    case 0x88: g_board.status0 = v; break;
    case 0x8A: g_board.status1 = v; break;
    case 0xC0:
        if (v == 0) g_board.reset();
        g_board.running = v != 0;
        break;
    default: break;
    }
}
uint16_t word16(uint32_t a) {   // the 16 bits a word of registers or program memory holds
    return area(a) == Area::registers ? register_read((a & 0x1FF) / 2) : g_board.program[(a & 0x1FFFF) / 4];
}
}  // namespace

uint8_t net_board_read8(uint32_t a) {
    switch (area(a)) {
    case Area::shared: return g_board.game_bank()[(a & 0xFFFF) ^ 2];
    case Area::none: return 0xFF;
    default: {
        uint16_t v = word16(a & ~3u);
        return (a & 3) == 0 ? uint8_t(v) : (a & 3) == 1 ? uint8_t(v >> 8) : 0;
    }
    }
}
uint16_t net_board_read16(uint32_t a) { return uint16_t(net_board_read8(a) << 8 | net_board_read8(a + 1)); }
uint32_t net_board_read32(uint32_t a) {
    return uint32_t(net_board_read8(a)) << 24 | net_board_read8(a + 1) << 16 | net_board_read8(a + 2) << 8 |
           net_board_read8(a + 3);
}

void net_board_write8(uint32_t a, uint8_t v) {
    if (area(a) == Area::shared) g_board.game_bank()[(a & 0xFFFF) ^ 2] = v;
}
void net_board_write16(uint32_t a, uint16_t v) {
    net_board_write8(a, uint8_t(v >> 8));
    net_board_write8(a + 1, uint8_t(v));
}
void net_board_write32(uint32_t a, uint32_t v) {
    switch (area(a)) {
    case Area::shared:
        for (int i = 0; i < 4; i++) net_board_write8(a + i, uint8_t(v >> (24 - 8 * i)));
        break;
    case Area::registers: register_write((a & 0x1FF) / 2, uint16_t((v >> 24) | ((v >> 8) & 0xFF00))); break;
    case Area::program: g_board.program[(a & 0x1FFFF) / 4] = uint16_t((v >> 24) | ((v >> 8) & 0xFF00)); break;
    case Area::none: break;
    }
}

void net_board_frame(uint64_t frame) {
    g_frame = frame;
    g_board.frame();
}

void net_board_stop() {
    if (!g_board.attached) return;
    g_board.stopping = true;
    if (g_board.connector.joinable()) g_board.connector.join();
    if (g_board.answerer.joinable()) g_board.answerer.join();
    for (Peer& p : g_board.peers) {
        p.send(tag("BYE!"), nullptr, 0);
        p.close();
    }
    if (g_board.listener != kNoSocket) close_socket(g_board.listener);
    if (Socket s = g_board.connected.exchange(kNoSocket); s != kNoSocket) close_socket(s);
}

std::vector<std::string> net_local_addresses() {
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return {};
#endif
    std::vector<std::string> out;
    for (const Interface4& i : interfaces4()) {
        char name[INET_ADDRSTRLEN] = {};
        inet_ntop(AF_INET, &i.addr, name, sizeof name);
        if (std::find(out.begin(), out.end(), name) == out.end()) out.push_back(name);
    }
#ifdef _WIN32
    WSACleanup();
#endif
    return out;
}
