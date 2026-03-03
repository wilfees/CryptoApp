#pragma once

extern "C" {
    const char* rabin_encrypt_text(const char* text);
    const char* rabin_decrypt_text(const char* text);

    void rabin_encrypt_file(const char* input, const char* output);
    void rabin_decrypt_file(const char* input, const char* output);
}