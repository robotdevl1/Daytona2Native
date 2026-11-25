// The network (link) board of Model 3 Step 2.x, for linked cabinets: two or
// more copies of the game, each on its own PC, racing each other through the
// game's own link code. Off unless --link is given: the bus then shows no
// board at 0xC0000000 and the game is a single cabinet (LINK ID SINGLE).
//
// The game's side (dayto2pe, found in its code; DAYTONA2_TECH.md, "The
// network board"): shared memory at 0xC0000000 (64 KB, two banks swapped
// every frame), registers at 0xC0010000 and the board's program memory at
// 0xC0020000, where the game also leaves its link settings. The board's own
// CPU (a 68000 running the uploaded program) is not run: its answers are
// given here, and the data goes over TCP. One PC hosts (the master, LINK ID
// MASTER) and the others join it (LINK ID SLAVE); every frame each sends its
// own block and gets back everyone's, in the order the cabinets' ring would
// have passed them on.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

struct LinkConfig {
    bool host = false;        // this PC is the master; otherwise it joins `address`
    std::string address;      // the master's address (joining); "auto": found on the network (UDP, same port)
    int port = 7700;          // TCP port
    int nodes = 2;            // cabinets in all (the master waits for them), 2-8
};

void net_board_start(const LinkConfig& config);   // before the game starts
bool net_board_attached();
int net_board_link_id();   // the LINK ID the EEPROM must hold: 0 SINGLE, 1 MASTER, 2 SLAVE
int net_board_cabinet();   // linked: this cabinet's number from 0 (the master), the game's CAR NUMBER; -1 before

// The game settings linked cabinets share (the master's, so that every
// cabinet runs the same race): bytes the link carries without looking at
// them. The master gives its own every frame (sent when they change); a
// joining PC gets them once linked (false before)
void net_board_set_shared(const std::vector<uint8_t>& settings);
bool net_board_shared(std::vector<uint8_t>& settings);

// The bus, 0xC0000000-0xC003FFFF, while attached
inline bool net_board_address(uint32_t a) { return (a >> 18) == (0xC0000000u >> 18); }
uint8_t net_board_read8(uint32_t a);
uint16_t net_board_read16(uint32_t a);
uint32_t net_board_read32(uint32_t a);
void net_board_write8(uint32_t a, uint8_t v);
void net_board_write16(uint32_t a, uint16_t v);
void net_board_write32(uint32_t a, uint32_t v);

void net_board_frame(uint64_t frame);   // the game thread, once a frame (start of VBlank)
void net_board_stop();    // at exit: tells the others

// This PC's IPv4 addresses on its networks (not the loopback), for the
// NETWORK tab: what the others type to join it
std::vector<std::string> net_local_addresses();

// Joining with "auto": the master found on the network so far ("" while
// looking). The master answers a UDP broadcast on the link's port number
std::string net_board_host_found();
bool net_board_linked();   // the cabinets numbered (the race can be linked)
