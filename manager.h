#pragma once

#include <vector>
#include <filesystem>
#include <fstream>
#include <string>
#include <iostream>
#include "password.h"

using namespace std;

class manager {
    private:
        fstream file;
        vector<password*> passwords;
        password* find(string name) {
            for (int i = 1; i < passwords.size(); i++) {
                if (passwords[i] -> getName() == name) {
                    return passwords[i];
                }
            } return nullptr;
        }
    public:
        int start() {
            if (sodium_init() < 0) {cout << "Initialization failed."; return 1;}

            filesystem::create_directories(".mdt/passwords/");

            if (!filesystem::exists(".mdt/passwords/vault")) {
                ofstream create(".mdt/passwords/vault", ios::binary);
            }

            file.open(".mdt/passwords/vault", ios::in | ios::out | ios::binary);

            string input, line[3];
            password* temp;

            if (filesystem::file_size(".mdt/passwords/vault") == 0) {
                cout << "Initializing new manager, please enter a master password.\n> ";
                getline(cin, input);

                temp = new password("manager", "master", "test", input);
                string str = temp -> toString();

                file.seekp(0, ios::end);
                file.write(str.data(), str.size());
                file.flush();
            }
            else {
                cout << "Please enter the master password.\n> ";
                getline(cin, input);

                getline(file, line[0]); getline(file, line[1]); getline(file, line[2]);
                password* temp = new password(line[0], line[1], line[2]);

                bool incorrect = true;
                while (incorrect) {
                    try {
                        incorrect = temp -> getPassword(input) != "test";
                    } catch (const exception&) {incorrect = true;}
                    if (incorrect) {
                        cout << "Incorrect. Please enter the master password.\n> ";
                        getline(cin, input);
                    }
                }

                while (getline(file, line[0])) {
                    getline(file, line[1]); getline(file, line[2]);
                    passwords.push_back(new password(line[0], line[1], line[2]));
                }
            }

            string cmd, purp, name;

            cout << "Welcome to the mdt password manager!\nPlease enter a command below.\n> ";

            while (getline(cin, input)) {
                // Split command
                istringstream stream(input);
                stream >> cmd;

                if (cmd == "exit") {return 0;}
                else if (cmd == "help") {
                    cout << "Full command list:\n" <<
                        "# exit \t\t\t\t\t- exits out of the program.\n" <<
                        "# help \t\t\t\t\t- lists out all commands and their parameters.\n" <<
                        "# add <name> <username> <password> \t- adds a password to the manager.\n" <<
                        "# remove <name> \t\t\t- removes a password from the manager.\n" <<
                        "# change <name> <password> \t\t- changes a password from the manager.\n" <<
                        "# get <name> \t\t\t\t- gets a password from the manager.\n";
                }
                else if (cmd == "add") {
                    string pass;
                    stream >> purp; stream >> name; stream >> pass;
                    if (purp == "" || name == "" || pass == "") {
                        cout << "Invalid command, please try again.";
                    }
                    else {
                        temp = new password(purp, name, pass, input);
                        string str = temp -> toString();

                        file.seekp(0, ios::end);
                        file.write(str.data(), str.size());
                        file.flush();

                        cout << "Password for \"" << name << "\" was added.\n";
                    }
                }
                else if (cmd == "remove") {

                }
                else if (cmd == "change") {

                }
                else if (cmd == "get") {
                    stream >> name;
                    cout << "Please enter the master password.\n> ";
                    getline(cin, input);
                    password* found = this -> find(name);
                    if (found == nullptr) {
                        cout << "The password for \"" << name << "\" could not be found.\n";
                    }
                    else {
                        cout << "The password for \"" << name << "\" is:\n" << found -> getPassword(input) << "\n";
                    }
                }
                else {cout << "Invalid command. Type \"help\" for a full list of commands.\n";}

                cout << "> ";
            }

            return 0;
        }
};
