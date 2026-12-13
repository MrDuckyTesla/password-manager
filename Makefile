
manager: main.cpp
	g++ main.cpp -o manager -lsodium

clean:
	rm -f manager *.o
	rm -rf .mdt
