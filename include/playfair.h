#pragma once
#include <vector>
#include <cstdint>
#include <string>

using std::vector;
using std::uint8_t;
using std::uint32_t;

vector<uint8_t> playfair_encrypt(const vector<uint8_t>& text,
                                 const vector<uint8_t>& matrix);
vector<uint8_t> playfair_decrypt(const vector<uint8_t>& cipher,
                                 const vector<uint8_t>& matrix);

vector<uint8_t> playfair_generate_matrix(const vector<uint8_t>& key);

extern "C" {
    void playfair_init_matrix(uint8_t* out_matrix256, int key_len);

    const char* playfair_encrypt_text(const char* text,
                                      const uint8_t* matrix256);
    const char* playfair_decrypt_text(const char* text,
                                      const uint8_t* matrix256);

    void playfair_encrypt_file(const char* in_path,
                               const char* out_path,
                               const uint8_t* matrix256);
    void playfair_decrypt_file(const char* in_path,
                               const char* out_path,
                               const uint8_t* matrix256);
}
