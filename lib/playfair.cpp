#include "playfair.h"
#include <fstream>
#include <iterator>
#include <cstring>
#include <cstdlib>
#include <stdexcept>
#include <random>
#include <sstream>
#include <iomanip>

using namespace std;

// ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ

static vector<uint8_t> key_generation(int range){
    ofstream mk_file("master_key.txt", ios::binary);
    
    random_device rd;
    mt19937 gen(rd());
    vector<uint8_t> key;
    uniform_int_distribution<> dis(32, 126);
    for (int i = 0; i < range; i++){
        uint8_t num = dis(gen);
        key.push_back(num);
        mk_file << num;
    }
    mk_file.close();
    return key;
}

static vector<uint8_t> read_all(const char* path) {
    ifstream f(path, ios::binary);
    if (!f) throw runtime_error(string("Не открыть файл: ") + path);

    return vector<uint8_t>((istreambuf_iterator<char>(f)),
                            istreambuf_iterator<char>());
}

static void write_all(const char* path, const vector<uint8_t>& data) {
    ofstream f(path, ios::binary);
    if (!f) throw runtime_error(string("Не открыть файл для записи: ") + path);

    f.write(reinterpret_cast<const char*>(data.data()), data.size());
}

// hex для текстового режима
static string to_hex(const vector<uint8_t>& data) {
    ostringstream out;
    out << uppercase << hex << setfill('0');
    for (uint8_t b : data) {
        out << setw(2) << static_cast<int>(b);
    }
    return out.str();
}
// hex в байты
static vector<uint8_t> from_hex(const char* text) {
    string hex_text = text ? string(text) : string();
    vector<uint8_t> data;

    if (hex_text.empty()) return data;

    if (hex_text.size() % 2 != 0) {
        throw runtime_error("HEX-строка должна иметь чётную длину");
    }

    data.reserve(hex_text.size() / 2);

    for (size_t i = 0; i < hex_text.size(); i += 2) {
        string byte_str = hex_text.substr(i, 2);
        unsigned int byte_val = static_cast<unsigned int>(stoul(byte_str, nullptr, 16));
        data.push_back(static_cast<uint8_t>(byte_val));
    }

    return data;
}

// поиск позиции символа в матрице 16×16
inline void find_pos(const vector<uint8_t>& matrix, uint8_t c,
                     uint32_t& r, uint32_t& c2)
{
    for (uint32_t i = 0; i < 256; i++) {
        if (matrix[i] == c) {
            r = i / 16;
            c2 = i % 16;
            return;
        }
    }

    r = c2 = 0;
}

// ГЕНЕРАЦИЯ МАТРИЦЫ 16×16 ПО КЛЮЧУ
vector<uint8_t> playfair_generate_matrix(const vector<uint8_t>& key)
{
    vector<uint8_t> matrix;
    matrix.reserve(256);

    bool used[256] = { false };

    // символы ключа, без повторений
    for (uint8_t c : key) {
        if (!used[c]) {
            used[c] = true;
            matrix.push_back(c);
        }
    }

    // остальные байты
    for (uint32_t i = 0; i < 256; i++) {
        if (!used[i]) {
            matrix.push_back(static_cast<uint8_t>(i));
        }
    }

    return matrix;
}

// ШИФРОВАНИЕ
vector<uint8_t> playfair_encrypt(const vector<uint8_t>& text,
                                 const vector<uint8_t>& matrix)
{
    vector<uint8_t> out;
    out.reserve(text.size());

    for (size_t i = 0; i < text.size(); i += 2) {

        uint8_t a = text[i];
        uint8_t b = (i + 1 < text.size()) ? text[i + 1] : 0x00;

        uint32_t ar, ac, br, bc;
        find_pos(matrix, a, ar, ac);
        find_pos(matrix, b, br, bc);

        if (ar == br) {
            // одинаковая строка
            ac = (ac + 1) % 16;
            bc = (bc + 1) % 16;
        }
        else if (ac == bc) {
            // одинаковый столбец
            ar = (ar + 1) % 16;
            br = (br + 1) % 16;
        }
        else {
            // прямоугольник
            std::swap(ac, bc);
        }

        out.push_back(matrix[ar * 16 + ac]);
        out.push_back(matrix[br * 16 + bc]);
    }

    return out;
}

// ДЕШИФРОВАНИЕ
vector<uint8_t> playfair_decrypt(const vector<uint8_t>& cipher,
                                 const vector<uint8_t>& matrix)
{
    vector<uint8_t> out;
    out.reserve(cipher.size());

    for (size_t i = 0; i < cipher.size(); i += 2) {

        uint8_t a = cipher[i];
        uint8_t b = (i + 1 < cipher.size()) ? cipher[i + 1] : 0x00;

        uint32_t ar, ac, br, bc;
        find_pos(matrix, a, ar, ac);
        find_pos(matrix, b, br, bc);

        if (ar == br) {
            ac = (ac + 15) % 16;
            bc = (bc + 15) % 16;
        }
        else if (ac == bc) {
            ar = (ar + 15) % 16;
            br = (br + 15) % 16;
        }
        else {
            std::swap(ac, bc);
        }

        out.push_back(matrix[ar * 16 + ac]);
        out.push_back(matrix[br * 16 + bc]);
    }

    return out;
}


// C-ИНТЕРФЕЙС

extern "C" {

    // инициализация матрицы для меню
void playfair_init_matrix(uint8_t* out_matrix256, int key_len)
{
    if (!out_matrix256) {
        return;
    }

    if (key_len <= 0) {
        key_len = 16;
    }

    vector<uint8_t> key = key_generation(key_len);
    vector<uint8_t> matrix = playfair_generate_matrix(key);
    memcpy(out_matrix256, matrix.data(), 256);
}

const char* playfair_encrypt_text(const char* text,
                                  const uint8_t* matrix256)
{
    static string result;

    if (!text || !matrix256) {
        result.clear();
        return result.c_str();
    }

    vector<uint8_t> in(text, text + strlen(text));
    vector<uint8_t> matrix(matrix256, matrix256 + 256);

    auto out = playfair_encrypt(in, matrix);
    result = to_hex(out);

    return result.c_str();
}

const char* playfair_decrypt_text(const char* text,
                                  const uint8_t* matrix256)
{
    static string result;

    if (!text || !matrix256) {
        result.clear();
        return result.c_str();
    }

    vector<uint8_t> in;
    try {
        in = from_hex(text);
    } catch (const runtime_error& e) {
        result = string("Ошибка HEX: ") + e.what();
        return result.c_str();
    } catch (const exception& e) {
        result = string("Ошибка при расшифровке: ") + e.what();
        return result.c_str();
    }

    vector<uint8_t> matrix(matrix256, matrix256 + 256);

    auto out = playfair_decrypt(in, matrix);
    result.assign(out.begin(), out.end());

    return result.c_str();
}

void playfair_encrypt_file(const char* in_path,
                           const char* out_path,
                           const uint8_t* matrix256)
{
    auto in = read_all(in_path);
    vector<uint8_t> matrix(matrix256, matrix256 + 256);

    auto out = playfair_encrypt(in, matrix);
    write_all(out_path, out);
}

void playfair_decrypt_file(const char* in_path,
                           const char* out_path,
                           const uint8_t* matrix256)
{
    auto in = read_all(in_path);
    vector<uint8_t> matrix(matrix256, matrix256 + 256);

    auto out = playfair_decrypt(in, matrix);
    write_all(out_path, out);
}

}
