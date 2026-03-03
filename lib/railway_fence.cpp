#include "railway_fence.h"
#include <fstream>
#include <iterator>
#include <cstring>
#include <cstdlib>
#include <stdexcept>
#include <sstream>
#include <iomanip>
#include <cctype>

using namespace std;

vector<uint8_t> railFence_encrypt(vector<uint8_t> text, uint32_t key) {
    if (key <= 1 || text.empty()) {
        return text;
    }

    // создаем "рельсы"
    vector<vector<uint8_t>> rails(key);
    uint32_t current_rail = 0;
    int8_t direction = 1;

    for (uint8_t character : text) {
        rails[current_rail].push_back(character);

        if (current_rail == 0) {
            direction = 1;
        } else if (current_rail == key - 1) {
            direction = -1;
        }

        current_rail = static_cast<uint32_t>(static_cast<int32_t>(current_rail) + direction);
    }

    vector<uint8_t> encrypted_text;
    encrypted_text.reserve(text.size());

    for (const auto& rail : rails) {
        encrypted_text.insert(encrypted_text.end(), rail.begin(), rail.end());
    }

    return encrypted_text;
}

// ДЕШИФРОВАНИЕ
vector<uint8_t> railFence_decrypt(vector<uint8_t> cipher, uint32_t key) {
    if (key <= 1 || cipher.empty()) {
        return cipher;
    }

    vector<uint32_t> rail_lengths(key, 0);
    uint32_t current_rail = 0;
    int8_t direction = 1;

    for (size_t i = 0; i < cipher.size(); ++i) {
        rail_lengths[current_rail]++;

        if (current_rail == 0) {
            direction = 1;
        } else if (current_rail == key - 1) {
            direction = -1;
        }
        current_rail = static_cast<uint32_t>(static_cast<int32_t>(current_rail) + direction);
    }

    vector<vector<uint8_t>> rails(key);
    size_t cipher_index = 0;

    for (uint32_t i = 0; i < key; ++i) {
        rails[i].reserve(rail_lengths[i]);
        for (uint32_t j = 0; j < rail_lengths[i]; ++j) {
            rails[i].push_back(cipher[cipher_index++]);
        }
    }

    vector<uint8_t> decrypted_text;
    decrypted_text.reserve(cipher.size());

    current_rail = 0;
    direction = 1;
    vector<uint32_t> read_positions(key, 0);

    for (size_t i = 0; i < cipher.size(); ++i) {
        decrypted_text.push_back(rails[current_rail][read_positions[current_rail]++]);

        if (current_rail == 0) {
            direction = 1;
        } else if (current_rail == key - 1) {
            direction = -1;
        }
        current_rail = static_cast<uint32_t>(static_cast<int32_t>(current_rail) + direction);
    }

    return decrypted_text;
}

static vector<uint8_t> rf_read_all(const char* path) {
    ifstream f(path, ios::binary);
    if (!f) throw runtime_error(string("Не открыть файл: ") + path);
    return vector<uint8_t>((istreambuf_iterator<char>(f)),
                                 istreambuf_iterator<char>());
}

static void rf_write_all(const char* path, const vector<uint8_t>& data) {
    ofstream f(path, ios::binary);
    if (!f) throw runtime_error(string("Не открыть файл для записи: ") + path);
    f.write(reinterpret_cast<const char*>(data.data()), data.size());
}

// hex для текстового режима
static string rf_to_hex(const vector<uint8_t>& data) {
    ostringstream out;
    out << uppercase << hex << setfill('0');
    for (uint8_t b : data) {
        out << setw(2) << static_cast<int>(b);
    }
    return out.str();
}

// hex в байты
static vector<uint8_t> rf_from_hex(const char* text) {
    string hex_text = text ? string(text) : string();
    vector<uint8_t> data;

    if (hex_text.empty()) return data;

    if (hex_text.size() % 2 != 0) {
        throw runtime_error("HEX-строка должна иметь чётную длину");
    }

    data.reserve(hex_text.size() / 2);

    for (size_t i = 0; i < hex_text.size(); i += 2) {
        unsigned char h1 = static_cast<unsigned char>(hex_text[i]);
        unsigned char h2 = static_cast<unsigned char>(hex_text[i + 1]);
        if (!isxdigit(h1) || !isxdigit(h2)) {
            throw runtime_error("HEX-строка содержит недопустимые символы");
        }

        string byte_str = hex_text.substr(i, 2);
        unsigned int byte_val = static_cast<unsigned int>(stoul(byte_str, nullptr, 16));
        data.push_back(static_cast<uint8_t>(byte_val));
    }

    return data;
}

extern "C" {

const char* railFence_encrypt_text(const char* text_utf8, int key) {
    static string result;

    vector<uint8_t> in(text_utf8, text_utf8 + strlen(text_utf8));
    auto out = railFence_encrypt(move(in), static_cast<uint32_t>(key));

    result = rf_to_hex(out);
    return result.c_str();
}

const char* railFence_decrypt_text(const char* text_utf8, int key) {
    static string result;

    vector<uint8_t> in;
    try {
        in = rf_from_hex(text_utf8);
    } catch (const runtime_error& e) {
        result = string("Ошибка HEX: ") + e.what();
        return result.c_str();
    } catch (const exception& e) {
        result = string("Ошибка при расшифровке: ") + e.what();
        return result.c_str();
    }

    auto out = railFence_decrypt(move(in), static_cast<uint32_t>(key));
    result.assign(out.begin(), out.end());
    return result.c_str();
}

// FILE
void railFence_encrypt_file(const char* in_path, const char* out_path, int key) {
    auto in = rf_read_all(in_path);
    auto out = railFence_encrypt(move(in), static_cast<uint32_t>(key));
    rf_write_all(out_path, out);
}

void railFence_decrypt_file(const char* in_path, const char* out_path, int key) {
    auto in = rf_read_all(in_path);
    auto out = railFence_decrypt(move(in), static_cast<uint32_t>(key));
    rf_write_all(out_path, out);
}

}