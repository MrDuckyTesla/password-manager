#pragma once

#include <string>
#include <cstring>
#include <stdexcept>
#include <fstream>
#include <sodium.h>

using namespace std;

class password {
    private:
        string purp;
        string name;
        string pass;
    public:
        password(string purp, string name, string pass, string master) : purp(purp), name(name) {
            this -> pass = encrypt(pass, master);
        }

        static string encrypt(string input, string master) {
            // Initialize encryption variables
            unsigned char salt[crypto_pwhash_SALTBYTES],
                key[crypto_secretbox_KEYBYTES],
                nonce[crypto_secretbox_NONCEBYTES];

            string encrypted(crypto_secretbox_MACBYTES + input.size(), '\0');

            // Give salt and nonce random values
            randombytes_buf(salt, sizeof(salt));
            randombytes_buf(nonce, sizeof(nonce));

            // Derive key from master
            if (crypto_pwhash(
                key, sizeof(key), master.c_str(), master.size(), salt,
                crypto_pwhash_OPSLIMIT_INTERACTIVE,
                crypto_pwhash_MEMLIMIT_INTERACTIVE,
                crypto_pwhash_ALG_ARGON2ID13
            ) != 0) {throw runtime_error("Key derivation failed");}

            if (crypto_secretbox_easy(
                reinterpret_cast<unsigned char*>(encrypted.data()),
                reinterpret_cast<const unsigned char*>(input.data()),
                input.size(), nonce, key
            )!= 0) {
                sodium_memzero(key, sizeof(key));
                throw runtime_error("Ecryption failed");
            }

            // append encryption values to password
            input.assign(reinterpret_cast<char*>(salt), sizeof(salt));
            input.append(reinterpret_cast<char*>(nonce), sizeof(nonce));
            input.append(encrypted);

            sodium_memzero(key, sizeof(key));

            return input;
        }
        string getPassword(string master) {
            return decrypt(this -> pass, master);
        }

        static string decrypt(string input, string master) {
            // Initialize decryption values
            unsigned char salt[crypto_pwhash_SALTBYTES],
                nonce[crypto_secretbox_NONCEBYTES],
                key[crypto_secretbox_KEYBYTES];

            // Check if valid password
             if (input.size() < sizeof(salt) + sizeof(nonce) + crypto_secretbox_MACBYTES) {
                throw runtime_error("Invalid encrypted password");
            }

            // Extract salt and nonce
            memcpy(salt, input.data(), sizeof(salt));
            memcpy(nonce,input.data() + sizeof(salt), sizeof(nonce));

            // Extract encrypted password and initialize decrypted
            string encrypted = input.substr(sizeof(salt) + sizeof(nonce)),
                decrypted(encrypted.size() - crypto_secretbox_MACBYTES, '\0');

            if (crypto_pwhash(
                key, sizeof(key), master.c_str(), master.size(), salt,
                crypto_pwhash_OPSLIMIT_INTERACTIVE,
                crypto_pwhash_MEMLIMIT_INTERACTIVE,
                crypto_pwhash_ALG_ARGON2ID13
            ) != 0) {throw runtime_error("Key derivation failed");}

            if (crypto_secretbox_open_easy(
                reinterpret_cast<unsigned char*>(decrypted.data()),
                reinterpret_cast<const unsigned char*>(encrypted.data()),
                encrypted.size(), nonce, key
            ) != 0) {
                sodium_memzero(key, sizeof(key));
                throw runtime_error("Decryption failed: incorrect master password or corrupted data");
            }

            sodium_memzero(key, sizeof(key));

            return decrypted;
        }

        password(string purp, string name, string pass) : purp(purp), name(name) {
            string decoded(pass.size(), '\0');
            size_t decodedLength;

            if (sodium_base642bin(
                reinterpret_cast<unsigned char*>(decoded.data()),
                decoded.size(), pass.c_str(), pass.size(), nullptr,
                &decodedLength, nullptr, sodium_base64_VARIANT_ORIGINAL
            ) != 0) {throw runtime_error("Base64 decoding failed");}

            decoded.resize(decodedLength);
            this -> pass = decoded;
        }

        string getName() {return name;}
        string getPurpose() {return purp;}

        string toString() {
            string encoded(sodium_base64_encoded_len(pass.size(), sodium_base64_VARIANT_ORIGINAL), '\0');

            if(sodium_bin2base64(
                encoded.data(), encoded.size(),
                reinterpret_cast<const unsigned char*>(pass.data()),
                pass.size(), sodium_base64_VARIANT_ORIGINAL
            ) == nullptr) {throw runtime_error("Base64 encoding failed");}

            encoded.resize(strlen(encoded.c_str()));

            return purp + "\n" + name + "\n" + encoded + "\n";
        }
};
