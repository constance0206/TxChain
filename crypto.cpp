#include "crypto.h"
#include <string>

// encrypt single character
char encryptChar(char c) {
    // capital letters A-Z
    if (c >= 'A' && c <= 'Z') {
        return ((c - 'A' + 3) % 26) + 'A';
    }
    // small characters a-z
    else if (c >= 'a' && c <= 'z') {
        return ((c - 'a' + 3) % 26) + 'a';
    }
    // numbers 0-9
    else if (c >= '0' && c <= '9') {
        return ((c - '0' + 3) % 10) + '0';
    }
    // special characters, no encryption
    else {
        return c;
    }
}

char decryptChar(char c) {
    // capital letters A-Z
    if (c >= 'A' && c <= 'Z') {
        return ((c - 'A' - 3 + 26) % 26) + 'A';
    }
    // small characters a-z
    else if (c >= 'a' && c <= 'z') {
        return ((c - 'a' - 3 + 26) % 26) + 'a';
    }
    // numbers 0-9
    else if (c >= '0' && c <= '9') {
        return ((c - '0' - 3 + 10) % 10) + '0';
    }
    // special characters, no decryption
    else {
        return c;
    }
}

std::string shift_encrypt(const std::string& plaintext) {
    std::string ciphertext = "";
    for (char c : plaintext) {
        ciphertext += encryptChar(c);
    }
    return ciphertext;
}

std::string shift_decrypt(const std::string& ciphertext) {
    std::string plaintext = "";
    for (char c : ciphertext) {
        plaintext += decryptChar(c);
    }
    return plaintext;
}

std::string extra_encrypt(const std::string& data) {
    std::string result = data;
    int shifts[] = {3, 7, 2, 5}; 
    
    for (size_t i = 0; i < result.length(); i++) {
        char c = result[i];
        int shift = shifts[i % 4]; 
        
        if (c >= 'A' && c <= 'Z') {
            result[i] = ((c - 'A' + shift) % 26) + 'A';
        } else if (c >= 'a' && c <= 'z') {
            result[i] = ((c - 'a' + shift) % 26) + 'a';
        } else if (c >= '0' && c <= '9') {
            result[i] = ((c - '0' + shift) % 10) + '0';
        }
  
    }
    return result;
}

std::string extra_decrypt(const std::string& data) {
    std::string result = data;
    int shifts[] = {3, 7, 2, 5};
    
    for (size_t i = 0; i < result.length(); i++) {
        char c = result[i];
        int shift = shifts[i % 4];
        
        if (c >= 'A' && c <= 'Z') {
            result[i] = ((c - 'A' - shift + 26) % 26) + 'A';
        } else if (c >= 'a' && c <= 'z') {
            result[i] = ((c - 'a' - shift + 26) % 26) + 'a';
        } else if (c >= '0' && c <= '9') {
            result[i] = ((c - '0' - shift + 10) % 10) + '0';
        }
    }
    return result;
}