#include <iostream>
#include <dlfcn.h>
#include <limits>
#include <string>
using namespace std;

enum class RabinAction {
    ENCRYPT = 1,
    DECRYPT = 2,
    BACK = 3
};

enum class RabinSource {
    TEXT = 1,
    FILE = 2,
    BACK = 3
};

void rabinCiph() {
    void* lib = dlopen("./librabinCrypto.so", RTLD_LAZY);
    if (!lib) {
        cerr << "Ошибка: не удалось загрузить librabinCrypto.so: " << dlerror() << endl;
        cout << "Нажмите Enter для продолжения...";
        cin.ignore();
        return;
    }

    typedef const char* (*EncryptTextFunc)(const char*);
    typedef const char* (*DecryptTextFunc)(const char*);
    typedef void (*EncryptFileFunc)(const char*, const char*);
    typedef void (*DecryptFileFunc)(const char*, const char*);

    EncryptTextFunc encryptText = (EncryptTextFunc)dlsym(lib, "rabin_encrypt_text");
    DecryptTextFunc decryptText = (DecryptTextFunc)dlsym(lib, "rabin_decrypt_text");
    EncryptFileFunc encryptFile = (EncryptFileFunc)dlsym(lib, "rabin_encrypt_file");
    DecryptFileFunc decryptFile = (DecryptFileFunc)dlsym(lib, "rabin_decrypt_file");

    if (!encryptText || !decryptText || !encryptFile || !decryptFile) {
        cerr << "Ошибка: не удалось загрузить функции из librabinCrypto.so: " << dlerror() << endl;
        dlclose(lib);
        cout << "Нажмите Enter для продолжения...";
        cin.ignore();
        return;
    }

    while (true) {
        system("clear");
        cout << "======== ШИФР РАБИНА ========" << endl;
        cout << "1 - Зашифровать" << endl;
        cout << "2 - Расшифровать" << endl;
        cout << "3 - Назад" << endl;
        cout << "Выбор: ";

        int action;
        if (!(cin >> action) || action < 1 || action > 3) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Ошибка: введите число от 1 до 3.\n";
            cout << "Нажмите Enter для продолжения...";
            cin.get();
            continue;
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        RabinAction act = static_cast<RabinAction>(action);
        if (act == RabinAction::BACK) break;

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
        RabinSource src = static_cast<RabinSource>(source);
        if (src == RabinSource::BACK) continue;

        if (act == RabinAction::ENCRYPT && src == RabinSource::TEXT) {
            string text;
            cout << "Введите текст для шифрования: ";
            getline(cin, text);
            if (text.empty()) { cout << "Ошибка: пустой ввод.\n"; continue; }
            const char* result = encryptText(text.c_str());
            cout << "Зашифрованный текст:\n" << result << endl;
            cout << "Нажмите Enter для продолжения..."; cin.get();
        }
        else if (act == RabinAction::DECRYPT && src == RabinSource::TEXT) {
            string text;
            cout << "Введите зашифрованный текст: ";
            getline(cin, text);
            if (text.empty()) { cout << "Ошибка: пустой ввод.\n"; continue; }
            const char* result = decryptText(text.c_str());
            cout << "Расшифрованный текст:\n" << result << endl;
            cout << "Нажмите Enter для продолжения..."; cin.get();
        }
        else if (act == RabinAction::ENCRYPT && src == RabinSource::FILE) {
            string input, output;
            cout << "Путь к файлу: "; getline(cin, input);
            cout << "Путь для сохранения: "; getline(cin, output);
            if (input.empty() || output.empty()) { cout << "Ошибка: пустой ввод.\n"; continue; }
            encryptFile(input.c_str(), output.c_str());
            cout << "Нажмите Enter для продолжения..."; cin.get();
        }
        else if (act == RabinAction::DECRYPT && src == RabinSource::FILE) {
            string input, output;
            cout << "Путь к зашифрованному файлу: "; getline(cin, input);
            cout << "Путь для сохранения: "; getline(cin, output);
            if (input.empty() || output.empty()) { cout << "Ошибка: пустой ввод.\n"; continue; }
            decryptFile(input.c_str(), output.c_str());
            cout << "Нажмите Enter для продолжения..."; cin.get();
        }
    }

    dlclose(lib);
}