#pragma once
#include <vector>
#include <cstdint>
#include <string>

using std::vector;
using std::uint8_t;
using std::uint32_t;

vector<uint8_t> railFence_encrypt(vector<uint8_t> text, uint32_t key);
vector<uint8_t> railFence_decrypt(vector<uint8_t> cipher, uint32_t key);

extern "C" {
    const char* railFence_encrypt_text(const char* text_utf8, int key);
    const char* railFence_decrypt_text(const char* text_utf8, int key);

    void railFence_encrypt_file(const char* in_path, const char* out_path, int key);
    void railFence_decrypt_file(const char* in_path, const char* out_path, int key);
}