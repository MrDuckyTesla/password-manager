#pragma once

#include <vector>
#include <filesystem>
#include <fstream>
#include <string>
#include <iostream>
#include <termios.h>
#include <unistd.h>
#include "password.h"

using namespace std;

class manager {
    private:
        fstream file;
        vector<password*> passwords;
        password* find(string name) {
            for (int i = 1; i < passwords.size(); i++) {
                if (passwords[i] -> getPurpose() == name) {
                    return passwords[i];
                }
            } return nullptr;
        }
        string checkPassword() {
            string input;
            password* temp = passwords[0];
            bool incorrect = true;

            cout << "Please enter the master password.\n>>> ";
            input = getHiddenInput();

            while (incorrect) {
                try {incorrect = temp -> getPassword(input) != "test";}
                catch (const exception&) {incorrect = true;}
                if (incorrect) {
                    cout << "Incorrect. Please enter the master password.\n>>> ";
                    input = getHiddenInput();
                }
            } return input;
        }
        string getHiddenInput() {
            termios oldSettings, newSettings;
            string input;

            tcgetattr(STDIN_FILENO, &oldSettings);
            newSettings = oldSettings;
            newSettings.c_lflag &= ~ECHO;

            tcsetattr(STDIN_FILENO, TCSANOW, &newSettings);

            getline(cin, input);

            tcsetattr(STDIN_FILENO, TCSANOW, &oldSettings);

            cout << '\n'; return input;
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
                cout << "Initializing new manager, please enter a master password.\n>>> ";
                input = getHiddenInput();

                temp = new password("manager", "master", "test", input);
                passwords.push_back(temp);
                string str = temp -> toString();

                file.seekp(0, ios::end);
                file.write(str.data(), str.size());
                file.flush();
            }
            else {

                getline(file, line[0]); getline(file, line[1]); getline(file, line[2]);
                temp = new password(line[0], line[1], line[2]);
                passwords.push_back(temp);

                checkPassword();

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
                        "# exit \t\t\t\t- exits out of the program.\n" <<
                        "# help \t\t\t\t- lists out all commands and their parameters.\n" <<
                        "# list \t\t\t\t- lists out all accounts saved within the manager.\n" <<
                        "# add <name> <username> \t- adds a password to the manager.\n" <<
                        "# remove <name> \t\t- removes a password from the manager.\n" <<
                        "# change <name> \t\t- changes a password from the manager.\n" <<
                        "# get <name> \t\t\t- gets a password from the manager.\n";
                }
                else if (cmd == "add") {
                    if (!(stream >> purp >> name)) {
                        cout << "Invalid command, please try again.";
                    }
                    else {
                        if (find(purp) == nullptr) {
                            cout << "Enter password for " << purp << ".\n>> ";
                            string pass = getHiddenInput();
                            temp = new password(purp, name, pass, checkPassword());
                            string str = temp -> toString();

                            file.clear();
                            file.seekp(0, ios::end);
                            file.write(str.data(), str.size());
                            file.flush();

                            passwords.push_back(temp);

                            cout << "Password for \"" << purp << "\" was added.\n";
                        } else {cout << "A password already exists for \"" << name << "\"\n.";}
                    }
                }
                else if (cmd == "remove") {

                }
                else if (cmd == "change") {

                }
                else if (cmd == "list") {
                    cout << "Listing out all " << passwords.size() - 1 << " accounts.\n";
                    string list = "# ";
                    for (int i = 1; i < passwords.size(); i++) {
                        list += passwords[i] -> getPurpose() + "    ";
                        if (i % 5 == 0) {list += "\n# ";}
                    } cout << list << "\n";
                }
                else if (cmd == "get") {
                    stream >> name;

                    string passwrd = checkPassword();

                    password* found = this -> find(name);

                    if (found == nullptr) {
                        cout << "The information for \"" << name << "\" could not be found.\n";
                    }
                    else {
                        cout << "The username and password for \"" << name << "\" are:\n# " << found -> getName() << "\n# " << found -> getPassword(passwrd) << "\n";
                    }
                }
                else {cout << "Invalid command. Type \"help\" for a full list of commands.\n";}

                cout << "> ";
            }

            return 0;
        }
};
