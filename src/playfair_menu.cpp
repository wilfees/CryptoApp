#include <iostream>
#include <dlfcn.h>
#include <limits>
#include <string>
#include <vector>
#include <cstdint>
#include <array>

using namespace std;

enum class PlayfairAction {
    ENCRYPT = 1,
    DECRYPT = 2,
    BACK = 3
};

enum class PlayfairSource {
    TEXT = 1,
    FILE = 2,
    BACK = 3
};

void playfairCiph() {
    void* lib = dlopen("./libplayfair.so", RTLD_LAZY);
    if (!lib) {
        cerr << "Ошибка: не удалось загрузить libplayfair.so: " << dlerror() << endl;
        cout << "Нажмите Enter для продолжения...";
        cin.ignore();
        return;
    }

    typedef const char* (*EncryptTextFunc)(const char*, const uint8_t*);
    typedef const char* (*DecryptTextFunc)(const char*, const uint8_t*);
    typedef void (*EncryptFileFunc)(const char*, const char*, const uint8_t*);
    typedef void (*DecryptFileFunc)(const char*, const char*, const uint8_t*);
    typedef void (*InitMatrixFunc)(uint8_t*, int);

    EncryptTextFunc encryptText = (EncryptTextFunc)dlsym(lib, "playfair_encrypt_text");
    DecryptTextFunc decryptText = (DecryptTextFunc)dlsym(lib, "playfair_decrypt_text");
    EncryptFileFunc encryptFile = (EncryptFileFunc)dlsym(lib, "playfair_encrypt_file");
    DecryptFileFunc decryptFile = (DecryptFileFunc)dlsym(lib, "playfair_decrypt_file");

    InitMatrixFunc initMatrix = (InitMatrixFunc)dlsym(lib, "playfair_init_matrix");

    if (!encryptText || !decryptText || !encryptFile || !decryptFile || !initMatrix) {
        cerr << "Ошибка: не удалось загрузить функции из libplayfair.so: " << dlerror() << endl;
        dlclose(lib);
        cout << "Нажмите Enter для продолжения...";
        cin.ignore();
        return;
    }

    array<uint8_t, 256> matrix{};
    initMatrix(matrix.data(), 16);

    while (true) {
        system("clear");
        cout << "============ ШИФР ПЛЕЙФЕРА ============\n";
        cout << "1 - Зашифровать\n";
        cout << "2 - Расшифровать\n";
        cout << "3 - Назад\n";
        cout << "Выбор: ";

        int action;
        if (!(cin >> action) || action < 1 || action > 3) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Ошибка: введите число от 1 до 3.\nНажмите Enter для продолжения...";
            cin.get();
            continue;
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        PlayfairAction act = static_cast<PlayfairAction>(action);
        if (act == PlayfairAction::BACK) break;

        cout << "1 - С консоли\n2 - С файла\n3 - Назад\nВыбор: ";
        int source;
        if (!(cin >> source) || source < 1 || source > 3) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Ошибка: введите число от 1 до 3.\nНажмите Enter для продолжения...";
            cin.get();
            continue;
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        PlayfairSource src = static_cast<PlayfairSource>(source);
        if (src == PlayfairSource::BACK) continue;

        if (src == PlayfairSource::TEXT) {
            string text;
            cout << "Введите текст: ";
            getline(cin, text);

            if (act == PlayfairAction::ENCRYPT) {
                const char* result = encryptText(text.c_str(), matrix.data());
                cout << "Зашифровано (HEX):\n" << result << endl;
            } 
            else {
                const char* result = decryptText(text.c_str(), matrix.data());
                cout << "Расшифровано (из HEX):\n" << result << endl;
            }

            cout << "Нажмите Enter для продолжения...";
            cin.get();
            continue;
        }

        if (src == PlayfairSource::FILE) {
            string input, output;
            cout << "Путь к входному файлу: ";
            getline(cin, input);
            cout << "Путь к выходному файлу: ";
            getline(cin, output);

            if (act == PlayfairAction::ENCRYPT) {
                encryptFile(input.c_str(), output.c_str(), matrix.data());
                cout << "Готово: файл зашифрован.\n";
            }
            else {
                decryptFile(input.c_str(), output.c_str(), matrix.data());
                cout << "Готово: файл расшифрован.\n";
            }

            cout << "Нажмите Enter для продолжения...";
            cin.get();
            continue;
        }
    }

    dlclose(lib);
}
