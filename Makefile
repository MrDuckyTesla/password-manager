
manager: main.cpp
	g++ main.cpp -o manager -lsodium

clean:
	rm -f manager *.o -r .mdt/
