
manager: main.cpp manager.h password.h
	g++ main.cpp -o manager -lsodium

clean:
	rm -f manager *.o -r .mdt/
