#ifndef CRYPTO_H
#define CRYPTO_H

#include <string>

char encryptChar(char c);
char decryptChar(char c);

std::string shift_encrypt(const std::string& data);
std::string shift_decrypt(const std::string& data);

std::string extra_encrypt(const std::string& data);
std::string extra_decrypt(const std::string& data);

#endif