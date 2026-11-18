// Sega 315-5881 security chip (Daytona USA 2 Power Edition's security board).
// The program writes encrypted 16-bit words to the chip's RAM, a sequence key
// and a start address, then reads the decrypted stream back one word at a time.
// A port of MAME's sega_315_5881_crypt_device (src/mame/sega/315-5881_crypt.cpp,
// BSD-3-Clause, Andreas Naive, Olivier Galibert, David Haywood): the
// uncompressed streams only. tools/crypt5881.py is the same in Python.
#pragma once
#include <cstdint>
#include <functional>

class Crypt5881 {
public:
    // read(n): the n-th 16-bit word of the chip's RAM
    void init(uint32_t game_key, std::function<uint16_t(uint32_t)> read) {
        key_ = game_key;
        read_ = std::move(read);
    }
    void set_address(uint32_t a) { addr_ = a, ready_ = false, first_read_ = true; }
    void set_subkey(uint16_t k) { subkey_ = k, ready_ = false; }
    uint16_t next();   // the next word of the stream (the first after an address is a dummy 0)

    static uint16_t block_decrypt(uint32_t game_key, uint16_t sequence_key, uint16_t counter, uint16_t data);

private:
    uint16_t get16();
    void start();
    uint32_t key_ = 0, addr_ = 0, header_ = 0;
    uint16_t subkey_ = 0, hist_ = 0;
    int size_ = 0, pos_ = 0;
    bool ready_ = false, first_read_ = false;
    std::function<uint16_t(uint32_t)> read_;
};
