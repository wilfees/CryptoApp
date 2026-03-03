#include <iostream>
#include <dlfcn.h>
#include <limits>
#include <string>
using namespace std;

enum class RailAction {
    ENCRYPT = 1,
    DECRYPT = 2,
    BACK = 3
};

enum class RailSource {
    TEXT = 1,
    FILE = 2,
    BACK = 3
};

void railCiph() {
    void* lib = dlopen("./librailway.so", RTLD_LAZY);
    if (!lib) {
        cerr << "Ошибка: не удалось загрузить librailway.so: " << dlerror() << endl;
        cout << "Нажмите Enter для продолжения...";
        cin.ignore();
        return;
    }

    typedef const char* (*EncryptTextFunc)(const char*, const int);
    typedef const char* (*DecryptTextFunc)(const char*, const int);
    typedef void (*EncryptFileFunc)(const char*, const char*, const int);
    typedef void (*DecryptFileFunc)(const char*, const char*, const int);

    EncryptTextFunc encryptText = (EncryptTextFunc)dlsym(lib, "railFence_encrypt_text");
    DecryptTextFunc decryptText = (DecryptTextFunc)dlsym(lib, "railFence_decrypt_text");
    EncryptFileFunc encryptFile = (EncryptFileFunc)dlsym(lib, "railFence_encrypt_file");
    DecryptFileFunc decryptFile = (DecryptFileFunc)dlsym(lib, "railFence_decrypt_file");

    if (!encryptText || !decryptText || !encryptFile || !decryptFile) {
        cerr << "Ошибка: не удалось загрузить функции из librailway.so: " << dlerror() << endl;
        dlclose(lib);
        cout << "Нажмите Enter для продолжения...";
        cin.ignore();
        return;
    }

    while (true) {
        system("clear");
        cout << "====== ШИФР ЖЕЛЕЗНОДОРОЖНОЙ ИЗГОРОДИ ======" << endl;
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
        RailAction act = static_cast<RailAction>(action);
        if (act == RailAction::BACK) break;

        cout << "1 - С консоли\n2 - С файла\n3 - Назад\nВыбор: ";
        int source;
        if (!(cin >> source) || source < 1 || source > 3) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Ошибка: введите число от 1 до 3.\n";
            cout << "Нажмите Enter для продолжения...";
            cin.get();
            continue;
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        RailSource src = static_cast<RailSource>(source);
        if (src == RailSource::BACK) continue;

        int key;
        cout << "Введите ключ (число рельсов): ";
        cin >> key;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        if (key < 2) { cout << "Ошибка: ключ должен быть >= 2.\n"; continue; }

        if (act == RailAction::ENCRYPT && src == RailSource::TEXT) {
            string text;
            cout << "Введите текст: ";
            getline(cin, text);
            const char* result = encryptText(text.c_str(), key);
            cout << "Зашифровано (HEX):\n" << result << endl;
            cout << "Нажмите Enter для продолжения..."; cin.get();
        }
        else if (act == RailAction::DECRYPT && src == RailSource::TEXT) {
            string text;
            cout << "Введите шифр (HEX): ";
            getline(cin, text);
            const char* result = decryptText(text.c_str(), key);
            cout << "Расшифровано (из HEX):\n" << result << endl;
            cout << "Нажмите Enter для продолжения..."; cin.get();
        }
        else if (act == RailAction::ENCRYPT && src == RailSource::FILE) {
            string input, output;
            cout << "Путь к исходному файлу: "; getline(cin, input);
            cout << "Путь для сохранения: "; getline(cin, output);
            encryptFile(input.c_str(), output.c_str(), key);
            cout << "Готово: файл зашифрован.\nНажмите Enter для продолжения...";
            cin.get();
        }
        else if (act == RailAction::DECRYPT && src == RailSource::FILE) {
            string input, output;
            cout << "Путь к зашифрованному файлу: "; getline(cin, input);
            cout << "Путь для сохранения: "; getline(cin, output);
            decryptFile(input.c_str(), output.c_str(), key);
            cout << "Готово: файл расшифрован.\nНажмите Enter для продолжения...";
            cin.get();
        }
    }

    dlclose(lib);
}