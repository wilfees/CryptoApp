#include <iostream>
#include <fstream>
#include <vector>
#include <random>
#include <string>
#include <stdexcept>
#include <sstream>
#include <iomanip>
#include <cstdint>
#include <cctype>

using namespace std;

// БАЗОВЫЕ ФУНКЦИИ

// возведение в степень по модулю
int64_t mod_pow(int64_t base, int64_t exp, int64_t mod) {
    int64_t result = 1;
    base %= mod;
    while (exp > 0) {
        if (exp & 1) result = (result * base) % mod;
        exp >>= 1;
        base = (base * base) % mod;
    }
    return result;
}

// расширенный алгоритм Евклида
int64_t gcd_ext(int64_t a, int64_t b, int64_t &x, int64_t &y) {
    if (b == 0) { x = 1; y = 0; return a; }
    int64_t x1, y1;
    int64_t g = gcd_ext(b, a % b, x1, y1);
    x = y1;
    y = x1 - (a / b) * y1;
    return g;
}

// проверка на простоту
bool isPrime(int64_t n) {
    if (n < 2) return false;
    if (n % 2 == 0 && n != 2) return false;
    for (int64_t i = 3; i * i <= n; i += 2)
        if (n % i == 0) return false;
    return true;
}

// генерация простого числа
int64_t generatePrime() {
    static random_device rd;
    static mt19937 gen(rd());
    uniform_int_distribution<int64_t> dist(1000, 9999);

    while (true) {
        int64_t p = dist(gen);
        if (isPrime(p) && p % 4 == 3) return p;
    }
}

// ОСНОВНОЙ АЛГОРИТМ РАБИНА

int64_t p, q, n;
bool rabin_ready = false;

void rabin_init() {
    p = generatePrime();
    do {
        q = generatePrime();
    } while (q == p);
    n = p * q;
}

void ensure_rabin_init() {
    if (!rabin_ready) {
        rabin_init();
        rabin_ready = true;
    }
}

int64_t rabin_encrypt_num(int64_t m) {
    return (m * m) % n;
}

vector<int64_t> rabin_decrypt_num(int64_t c) {
    vector<int64_t> roots;
    int64_t mp = mod_pow(c, (p + 1) / 4, p);
    int64_t mq = mod_pow(c, (q + 1) / 4, q);

    int64_t yp, yq;
    gcd_ext(p, q, yp, yq);

    auto norm = [](int64_t value, int64_t mod) {
        value %= mod;
        if (value < 0) value += mod;
        return value;
    };

    int64_t r1 = norm(mp * q * yq + mq * p * yp, n);
    int64_t r2 = norm(-r1, n);
    int64_t r3 = norm(mp * q * yq - mq * p * yp, n);
    int64_t r4 = norm(-r3, n);

    roots = {r1, r2, r3, r4};
    return roots;
}

// ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ

static inline int64_t rabin_pack_byte(uint8_t value) {
    uint16_t packed = static_cast<uint16_t>(value) << 8 | static_cast<uint16_t>(value);
    return static_cast<int64_t>(packed);
}

static bool rabin_try_unpack_byte(int64_t root, uint8_t& value) {
    if (root < 0 || root > 0xFFFF) {
        return false;
    }

    uint16_t packed = static_cast<uint16_t>(root);
    uint8_t hi = static_cast<uint8_t>(packed >> 8);
    uint8_t lo = static_cast<uint8_t>(packed & 0xFF);

    if (hi != lo) {
        return false;
    }

    value = hi;
    return true;
}

string rabin_encrypt_str(const string& text) {
    string enc;
    for (unsigned char c : text) {
        int64_t m = rabin_pack_byte(c);
        int64_t e = rabin_encrypt_num(m);
        for (int i = 0; i < 8; i++)
            enc.push_back((char)((e >> (i * 8)) & 0xFF));
    }
    return enc;
}

string rabin_decrypt_str(const string& enc) {
    if (enc.size() % 8 != 0) {
        throw runtime_error("Некорректная длина шифртекста");
    }

    string dec;
    for (size_t i = 0; i < enc.size(); i += 8) {
        int64_t val = 0;
        for (int j = 0; j < 8; j++)
            val |= ((uint64_t)(unsigned char)enc[i + j]) << (j * 8);

        vector<int64_t> roots = rabin_decrypt_num(val);
        uint8_t decoded = 0;
        bool found = false;
        for (auto r : roots) {
            if (rabin_try_unpack_byte(r, decoded)) {
                found = true;
                break;
            }
        }

        if (!found) {
            throw runtime_error("Не удалось однозначно восстановить символ");
        }

        dec.push_back(static_cast<char>(decoded));
    }
    return dec;
}

// hex-преобразования

string to_hex(const string& data) {
    stringstream ss;
    for (unsigned char c : data)
        ss << hex << uppercase << setw(2) << setfill('0') << (int)c;
    return ss.str();
}

string from_hex(const string& hexstr) {
    string data;

    if (hexstr.empty()) return data;

    if (hexstr.size() % 2 != 0) {
        throw runtime_error("HEX-строка должна иметь чётную длину");
    }

    data.reserve(hexstr.size() / 2);

    for (size_t i = 0; i < hexstr.size(); i += 2) {
        unsigned char h1 = static_cast<unsigned char>(hexstr[i]);
        unsigned char h2 = static_cast<unsigned char>(hexstr[i + 1]);
        if (!isxdigit(h1) || !isxdigit(h2)) {
            throw runtime_error("HEX-строка содержит недопустимые символы");
        }

        string byte = hexstr.substr(i, 2);
        char chr = static_cast<char>(stoul(byte, nullptr, 16));
        data.push_back(chr);
    }

    return data;
}

// ШИФРОВАНИЕ/ДЕШИФРОВАНИЕ ФАЙЛОВ

void rabin_encrypt_file_proc(const string& in, const string& out) {
    ifstream fin(in, ios::binary);
    ofstream fout(out, ios::binary);
    if (!fin || !fout) throw runtime_error("Ошибка открытия файла");

    char ch;
    while (fin.get(ch)) {
        int64_t m = rabin_pack_byte(static_cast<unsigned char>(ch));
        int64_t e = rabin_encrypt_num(m);
        for (int i = 0; i < 8; i++)
            fout.put((char)((e >> (i * 8)) & 0xFF));
    }
}

void rabin_decrypt_file_proc(const string& in, const string& out) {
    ifstream fin(in, ios::binary);
    ofstream fout(out, ios::binary);
    if (!fin || !fout) throw runtime_error("Ошибка открытия файла");

    string buf(8, '\0');
    while (fin.read(&buf[0], 8)) {
        int64_t val = 0;
        for (int i = 0; i < 8; i++)
            val |= ((uint64_t)(unsigned char)buf[i]) << (i * 8);

        vector<int64_t> roots = rabin_decrypt_num(val);
        uint8_t decoded = 0;
        bool found = false;
        for (auto r : roots) {
            if (rabin_try_unpack_byte(r, decoded)) {
                found = true;
                break;
            }
        }

        if (!found) {
            throw runtime_error("Не удалось однозначно восстановить символ из файла");
        }

        fout.put(static_cast<char>(decoded));
    }
}

// ЭКСПОРТИРУЕМЫЕ ФУНКЦИИ

extern "C" {

const char* rabin_encrypt_text(const char* text) {
    static string result;
    try {
        ensure_rabin_init();
        string enc = rabin_encrypt_str(text);
        result = to_hex(enc);
    } catch (const exception& e) {
        result = string("Ошибка при шифровании: ") + e.what();
    }
    return result.c_str();
}

const char* rabin_decrypt_text(const char* text) {
    static string result;
    try {
        ensure_rabin_init();
        string bin = from_hex(text);
        result = rabin_decrypt_str(bin);
    } catch (const runtime_error& e) {
        result = string("Ошибка HEX: ") + e.what();
    } catch (const exception& e) {
        result = string("Ошибка при расшифровке: ") + e.what();
    }
    return result.c_str();
}

void rabin_encrypt_file(const char* input, const char* output) {
    try {
        ensure_rabin_init();
        rabin_encrypt_file_proc(input, output);
        cout << "Готово: файл зашифрован: " << output << endl;
    } catch (const exception& e) {
        cerr << "Ошибка: " << e.what() << endl;
    }
}

void rabin_decrypt_file(const char* input, const char* output) {
    try {
        ensure_rabin_init();
        rabin_decrypt_file_proc(input, output);
        cout << "Готово: файл расшифрован: " << output << endl;
    } catch (const exception& e) {
        cerr << "Ошибка: " << e.what() << endl;
    }
}

}
