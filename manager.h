#pragma once

#include <cstddef>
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
        int total = 1;
        password* find(string name) {
            string line[3]; file.clear(); file.seekg(0);
            while(getline(file, line[0]) && getline(file, line[1]) && getline(file, line[2])) {
                if (line[0] == name) {return new password(line[0], line[1], line[2]);}
            } return nullptr;
        }
        bool exists(string name) {
            password* temp = find(name);
            if (temp == nullptr) {return false;}
            delete temp; return true;
        }
        string checkPassword() {
            string input;
            password* temp = find("manager");
            if (temp == nullptr) {throw runtime_error("Missing master password.");}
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
            } delete temp; return input;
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

        bool initialize() {
            if (sodium_init() < 0) {cout << "Initialization failed."; return false;}

            filesystem::create_directories(".mdt/passwords/");

            if (!filesystem::exists(".mdt/passwords/vault")) {
                ofstream create(".mdt/passwords/vault", ios::binary);
            }

            file.open(".mdt/passwords/vault", ios::in | ios::out | ios::binary);

            string input, line[3];

            if (filesystem::file_size(".mdt/passwords/vault") == 0) {
                cout << "Initializing new manager, please enter a master password.\n>>> ";
                input = getHiddenInput();

                password temp("manager", "master", "test", input);
                string str = temp.toString();

                file.seekp(0, ios::end);
                file.write(str.data(), str.size());
                file.flush();
            }
            else {
                    if (!getline(file, line[0]) || !getline(file, line[1]) || !getline(file, line[2])) {
                        cout << "Invallid vault format.\n"; return false;
                    }

                    else if (line[0] != "manager" || line[1] != "master") {
                        cout << "Missing master password entry.\n"; return false;
                    }

                    else {
                        password temp(line[0], line[1], line[2]);

                        while(getline(file, line[0])) {
                            if (!getline(file, line[1]) || !getline(file, line[2])) {
                                cout << "Corrupted or incomplete vault entry.\n";
                                return false;
                            } total++;
                        }
                    }
            } return true;
        }
        string command(istringstream &stream) {
            string cmd, purp, name, line[3];
            stream >> cmd;
            if (cmd == "help") {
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
                    cout << "Invalid command, please try again.\n";
                }
                else {
                    if (!exists(purp)) {
                        cout << "Enter password for " << purp << ".\n>> ";
                        string pass = getHiddenInput();
                        password temp(purp, name, pass, checkPassword());
                        string str = temp.toString();

                        file.clear();
                        file.seekp(0, ios::end);
                        file.write(str.data(), str.size());
                        file.flush();

                        if (file) {total++; cout << "Password for \"" << purp << "\" was added.\n";}
                        else {cout << "Failed to write to vault.";}

                    } else {cout << "A password already exists for \"" << name << "\"\n.";}
                }
            }
            else if (cmd == "remove" || cmd == "rm") {
                if (!(stream >> purp)) {cout << "Invalid Syntax for remove.\n";}
                else if (purp == "manager") {cout << "Cannot remove test password from manager.\n";}
                else if (!exists(purp)) {cout << "Could not find entry for \"" << purp << "\".\n";}
                else {
                    fstream tempfile(".mdt/passwords/temp", ios::out | ios::binary | ios::trunc);

                    file.clear(); file.seekg(0);
                    checkPassword();
                    while(getline(file, line[0]) && getline(file, line[1]) && getline(file, line[2])) {
                        if (line[0] != purp) {
                            tempfile << line[0] << "\n" << line[1] << "\n" << line[2] << "\n";
                        }
                    } tempfile.flush();

                    if (!tempfile) {cout << "Failed to write to temporary file.\n";}
                    else {
                        file.close(); tempfile.close();
                        filesystem::rename(".mdt/passwords/temp", ".mdt/passwords/vault");
                        file.open(".mdt/passwords/vault", ios::in | ios::out | ios::binary);
                        total--;
                        cout << "Removed entry for \"" << purp << "\".\n";
                    } if (tempfile.is_open()) {tempfile.close();}
                }
            }
            else if (cmd == "change" || cmd == "ch") {
                if (!(stream >> purp)) {cout << "Invalid Syntax for change.\n";}
                else if (purp == "manager") {cout << "Cannot change test password from manager.\n";}
                else if (!exists(purp)) {cout << "Could not find entry for \"" << purp << "\".";}
                else {
                    fstream tempfile(".mdt/passwords/temp", ios::out | ios::binary | ios::trunc);

                    file.clear(); file.seekg(0);
                    cout << "Enter new password for \"" << purp << "\". \n >> ";
                    string newpass = getHiddenInput(), master = checkPassword();
                    while(getline(file, line[0]) && getline(file, line[1]) && getline(file, line[2])) {
                        if (line[0] != purp) {
                            tempfile << line[0] << "\n" << line[1] << "\n" << line[2] << "\n";
                        }
                        else {
                            password temp(line[0], line[1], newpass, master);
                            tempfile << temp.toString();
                        }
                    } tempfile.flush();

                    if (!tempfile) {cout << "Failed to write to temporary file.\n";}
                    else {
                        file.close(); tempfile.close();
                        filesystem::rename(".mdt/passwords/temp", ".mdt/passwords/vault");
                        file.open(".mdt/passwords/vault", ios::in | ios::out | ios::binary);
                        cout << "Changed password for \"" << purp << "\".\n";
                    } if (tempfile.is_open()) {tempfile.close();}
                }
            }
            else if (cmd == "list" || cmd == "ls") {
                if (total > 1) {
                    cout << "Listing out " << total - 1 << " account(s).\n";
                    string list = "# "; int i = 0; file.clear(); file.seekg(0);
                    getline(file, line[0]); getline(file, line[1]); getline(file, line[2]);
                    while(getline(file, line[0]) && getline(file, line[1]) && getline(file, line[2])) {
                        list += line[0] + "    "; i++;
                        if (i % 5 == 0) {list += "\n# ";}
                    } cout << list << "\n";
                } else {cout << "No passwords to list!\n";}
            }
            else if (cmd == "get") {
                if (!(stream >> purp)) {cout << "Invalid Syntax for get.\n";}
                else {
                    string passwrd = checkPassword();

                    password* found = this -> find(purp);

                    if (found == nullptr) {cout << "The information for \"" << purp << "\" could not be found.\n";}
                    else {
                        cout << "The username and password for \"" << purp << "\" are:\n# " << found -> getName() << "\n# " << found -> getPassword(passwrd) << "\n";
                        delete found;
                    }
                }
            } else if (cmd == "exit") {if (file.is_open()) {file.close();}}
            else {cout << "Invalid command. Use \"help\" for a full list of commands.\n";}
            return cmd;
        }
    public:
        int start() {
            string input;
            if (!initialize()) {return -1;}

            cout << "Welcome to the mdt password manager!\nPlease enter a command below.\n> ";

            while (getline(cin, input)) {
                istringstream stream(input);

                if (command(stream) == "exit") {
                    return 0;
                }

                cout << "> ";
            }

            return 0;
        }

        int start(int argc, char* argv[]) {
            if (argc == 1) {return start();}

            string args;
            for (int i = 1; i < argc; i++) {
                args += string(argv[i]) + " ";
            } istringstream stream(args);

            string input;
            if (!initialize()) {return -1;}

            command(stream);
            file.close();

            return 0;
        }
};
