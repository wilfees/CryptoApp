all: libplayfair.so librabinCrypto.so librailway.so main

libplayfair.so: lib/playfair.cpp
	g++ -Wall -fPIC -std=c++17 -Iinclude -shared -o libplayfair.so lib/playfair.cpp

librabinCrypto.so: lib/rabin_crypto.cpp
	g++ -Wall -fPIC -std=c++17 -Iinclude -shared -o librabinCrypto.so lib/rabin_crypto.cpp -ldl -lgmp -lgmpxx

librailway.so: lib/railway_fence.cpp
	g++ -Wall -fPIC -std=c++17 -Iinclude -shared -o librailway.so lib/railway_fence.cpp

main: src/main.cpp src/playfair_menu.cpp src/rabin_crypto_menu.cpp src/railway_fence_menu.cpp
	g++ -Wall -std=c++17 -Iinclude -o CryptoApp src/main.cpp src/playfair_menu.cpp src/rabin_crypto_menu.cpp src/railway_fence_menu.cpp -ldl -lgmp -lgmpxx

clean:
	rm -f *.so main
