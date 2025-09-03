#ifndef ENCRYPTION_HPP
#define ENCRYPTION_HPP

#include <string>
#include <vector>

class Encryption {
public:
    // Simple XOR encryption for demonstration purposes
    // In a real application, use a proper encryption library
    static std::string encryptString(const std::string& input, const std::string& key);
    static std::string decryptString(const std::string& input, const std::string& key);
    static std::string hashString(const std::string& input); // Simple hashing for filenames
};

#endif // ENCRYPTION_HPP
