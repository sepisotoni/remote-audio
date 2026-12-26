CXXFLAGS = -std=c++17 -O2 -Wall
WIN = x86_64-w64-mingw32-g++
WINLIBS = -static -lws2_32 -lbcrypt -lole32 -lsetupapi -lnewdev -lavrt -luuid
.PHONY: linux windows test
linux:
	mkdir -p build/linux
	g++ $(CXXFLAGS) src/sender.cpp -o build/linux/ra-sender -lcrypto -pthread
	g++ $(CXXFLAGS) src/receiver.cpp -o build/linux/ra-receiver -lcrypto -pthread
test: linux
	g++ $(CXXFLAGS) tests/test_core.cpp -o build/linux/test_core -lcrypto -pthread
	./build/linux/test_core
	g++ $(CXXFLAGS) tests/udp_session_test.cpp -o build/linux/udp_session_test -lcrypto -pthread
	./build/linux/udp_session_test
	g++ $(CXXFLAGS) tests/endpoint_gain_test.cpp -o build/linux/endpoint_gain_test
	./build/linux/endpoint_gain_test
	sh tests/e2e.sh build/linux
windows:
	mkdir -p build/win
	$(WIN) $(CXXFLAGS) src/sender.cpp -o build/win/ra-sender.exe $(WINLIBS)
	$(WIN) $(CXXFLAGS) src/receiver.cpp -o build/win/ra-receiver.exe $(WINLIBS)
	$(WIN) $(CXXFLAGS) -municode src/driver.cpp -o build/win/ra-driver.exe $(WINLIBS)

	$(WIN) $(CXXFLAGS) -municode -mwindows src/tray.cpp -o build/win/LANAudio.exe -static -luser32 -lshell32