#pragma once

#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <termios.h>
#include <unistd.h>
#include "password.h"

using namespace std;

class manager {
    private:
        fstream file;
        int total = 1;
        const string path = string(getenv("HOME")) + "/.mdt/passwords/";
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
            string vault = path + "vault";
            if (sodium_init() < 0) {cout << "Initialization failed."; return false;}

            filesystem::create_directories(path);

            if (!filesystem::exists(vault)) {
                ofstream create(vault, ios::binary);
            }

            file.open(vault, ios::in | ios::out | ios::binary);

            string input, line[3];

            if (filesystem::file_size(vault) == 0) {
                cout << "Initializing new manager, please enter a master password.\n>>> ";
                input = getHiddenInput();

                password temp("manager", "master", "test", input);
                string str = temp.toString();

                file.seekp(0, ios::end);
                file.write(str.data(), str.size());
                file.flush();
            }
            else {
                    if (getline(file, line[0]) && !(getline(file, line[1]) && getline(file, line[2]))) {

                        bool incorrect = true;
                        string decrypted;

                        cout << "The vault is locked! Please enter the decryption password.\n>>> ";

                        while (incorrect) {
                            try {
                                decrypted = password::decrypt(line[0], getHiddenInput());
                                incorrect = false;
                            }
                            catch (const exception&) {
                                cout << "Incorrect. Please enter the decryption password.\n>>> ";
                            }
                        }

                        file.close();

                        ofstream tempfile(path + "temp", ios::binary | ios::trunc);
                        tempfile << decrypted; tempfile.close();

                        filesystem::rename(path + "temp", path + "vault");

                        file.open(path + "vault", ios::in | ios::out | ios::binary);

                        file.clear(); file.seekg(0);

                        if (!getline(file, line[0]) || !getline(file, line[1]) || !getline(file, line[2])) {
                            cout << "Invalid vault format.\n"; return false;
                        }

                    }

                    if (line[0] != "manager" || line[1] != "master") {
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
                    "# get <name> \t\t\t- gets a username and password from the manager.\n" <<
                    "# change-master\t\t\t- changes the master password of the manager.\n" <<
                    "# lock \t\t\t\t- encrypts the entire vault with a password.\n";
            }
            else if (cmd == "add") {
                if (!(stream >> purp >> name)) {
                    cout << "Invalid command, please try again.\n";
                }
                else {
                    if (!exists(purp)) {
                        string master = checkPassword();
                        cout << "Enter password for " << purp << ".\n>> ";
                        string pass = getHiddenInput();
                        password temp(purp, name, pass, master);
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
                    checkPassword(); file.clear(); file.seekg(0);
                    fstream tempfile(path + "temp", ios::out | ios::binary | ios::trunc);
                    while(getline(file, line[0]) && getline(file, line[1]) && getline(file, line[2])) {
                        if (line[0] != purp) {
                            tempfile << line[0] << "\n" << line[1] << "\n" << line[2] << "\n";
                        }
                    } tempfile.flush();

                    if (!tempfile) {cout << "Failed to write to temporary file.\n";}
                    else {
                        file.close(); tempfile.close();
                        filesystem::rename(path + "temp", path + "vault");
                        file.open(path + "vault", ios::in | ios::out | ios::binary);
                        total--;
                        cout << "Removed entry for \"" << purp << "\".\n";
                    } if (tempfile.is_open()) {tempfile.close();}
                }
            }
            else if (cmd == "change" || cmd == "ch" || cmd =="set") {
                if (!(stream >> purp)) {cout << "Invalid Syntax for change.\n";}
                else if (purp == "manager") {cout << "Cannot change test password from manager.\n";}
                else if (!exists(purp)) {cout << "Could not find entry for \"" << purp << "\".";}
                else {
                    string master = checkPassword();
                    cout << "Enter new password for \"" << purp << "\". \n >> ";
                    string newpass = getHiddenInput();
                    fstream tempfile(path + "temp", ios::out | ios::binary | ios::trunc);

                    file.clear(); file.seekg(0);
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
                        filesystem::rename(path + "temp", path + "vault");
                        file.open(path + "vault", ios::in | ios::out | ios::binary);
                        cout << "Changed password for \"" << purp << "\".\n";
                    } if (tempfile.is_open()) {tempfile.close();}
                }
            }
            else if (cmd == "change-master" || cmd == "cm" || cmd == "set-master") {
                string master = checkPassword();
                cout << "Please enter a new master password.\n>>> " ;
                string newpass = getHiddenInput();

                fstream tempfile(path + "temp", ios::out | ios::binary | ios::trunc);

                file.clear(); file.seekg(0);
                while(getline(file, line[0]) && getline(file, line[1]) && getline(file, line[2])) {

                    password temp(line[0], line[1], line[2]);
                    password newp(line[0], line[1], temp.getPassword(master), newpass);
                    tempfile << newp.toString();

                } tempfile.flush();

                if (!tempfile) {cout << "Failed to write to temporary file.\n";}
                else {
                    file.close(); tempfile.close();
                    filesystem::rename(path + "temp", path + "vault");
                    file.open(path + "vault", ios::in | ios::out | ios::binary);
                    cout << "Changed master password.\n";
                } if (tempfile.is_open()) {tempfile.close();}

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
            }
            else if (cmd == "lock" || cmd == "encrypt") {
                checkPassword();

                file.clear(); file.seekg(0);
                stringstream buffer;
                buffer << file.rdbuf();

                cout << "Please enter encryption password for vault.\n>>> ";
                string encrypted = password::encrypt(buffer.str(), getHiddenInput());

                fstream tempfile(path + "temp", ios::out | ios::binary | ios::trunc);
                tempfile << encrypted; tempfile.flush();

                if (!tempfile) {cout << "Failed to write to temporary file.\n";}
                else {
                    file.close(); tempfile.close();
                    filesystem::rename(path + "temp", path + "vault");
                    file.open(path + "vault", ios::in | ios::out | ios::binary);
                    cout << "Successfully encrypted vault. On open, enter the password to unlock.\n";
                } if (tempfile.is_open()) {tempfile.close();}

            }
            else if (cmd == "exit") {if (file.is_open()) {file.close();}}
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

                string cmd = command(stream);
                if (cmd == "exit" || cmd == "lock" || cmd == "encrypt") {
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
