#include "manager.h"
#include <iostream>
#include <sstream>

using namespace std;

int main(int argc, char* argv[]) {
    manager* m = new manager();
    m -> start(argc, argv);
};
