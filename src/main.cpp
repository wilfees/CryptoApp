#include <iostream>
#include <limits>
#include <cstdlib>
#include "playfair_menu.h"
#include "rabin_crypto_menu.h"
#include "railway_fence_menu.h"

using namespace std;

enum class CiphType {
    PLAYFAIR = 1,
    RABIN = 2,
    RAIL = 3,
    EXIT = 4
};

int main() {
    while (true) {
        try {
            system("clear");
            cout << "=== CryptoApp ===" << endl;
            cout << "1. Плейфер" << endl;
            cout << "2. Рабин" << endl;
            cout << "3. Железнодорожная изгородь" << endl;
            cout << "4. Выход" << endl;
            cout << "Выбор: ";

            int input;
            if (!(cin >> input) || input < 1 || input > 4) {
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                throw runtime_error("Ошибка: введите число от 1 до 4.");
            }
            cin.ignore(numeric_limits<streamsize>::max(), '\n');

            CiphType choice = static_cast<CiphType>(input);
            switch (choice) {
                case CiphType::PLAYFAIR:
                    playfairCiph();
                    break;

                case CiphType::RABIN:
                    rabinCiph();
                    break;

                case CiphType::RAIL:
                    railCiph();
                    break;

                case CiphType::EXIT:
                    cout << "Завершение программы..." << endl;
                    return 0;
            }
        } catch (const exception& e) {
            cerr << e.what() << endl;
            cout << "Нажмите Enter для продолжения...";
            cin.get();
        }
    }
}