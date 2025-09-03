#include "security/Encryption.hpp"
#include <algorithm>
#include <functional>

// Simple XOR encryption for demonstration
// In a production environment, use a proper encryption library
std::string Encryption::encryptString(const std::string& input, const std::string& key) {
    std::string output = input;
    for (size_t i = 0; i < output.size(); ++i) {
        output[i] ^= key[i % key.size()];
    }
    return output;
}

std::string Encryption::decryptString(const std::string& input, const std::string& key) {
    // XOR encryption is symmetric, so decryption is the same as encryption
    return encryptString(input, key);
}

// Simple hash function for filenames
std::string Encryption::hashString(const std::string& input) {
    std::hash<std::string> hasher;
    size_t hash = hasher(input);
    
    // Convert the hash to a string
    std::string hashStr = std::to_string(hash);
    
    // We'll return just the first 8 characters to keep filenames manageable
    return hashStr.substr(0, 8);
}
