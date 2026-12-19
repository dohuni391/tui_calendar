#include "security/UserManager.hpp"
#include "security/Encryption.hpp"
#include <iostream>
#include <fstream>
#include <filesystem>

// Define static constants
const std::string UserManager::USER_DATA_FILE = "calendar_data/users.bin";
const std::string UserManager::LAST_USER_FILE = "calendar_data/last_user.bin";

UserManager::UserManager() {
    // Load existing user data if available
    loadUsers();
}

void UserManager::addUser(const std::string& username, User::Role role) {
    _userRoles[username] = role;
    saveUsers();
}

bool UserManager::userExists(const std::string& username) const {
    return _userRoles.find(username) != _userRoles.end();
}

User::Role UserManager::getUserRole(const std::string& username) const {
    auto it = _userRoles.find(username);
    if (it != _userRoles.end()) {
        return it->second;
    }
    return User::Role::GUEST;
}

void UserManager::saveLastLoggedInUser(const User& user) {
    _lastLoggedInUser = user;
    
    // Create directory if it doesn't exist
    std::error_code ec;
    if (!std::filesystem::exists("calendar_data", ec)) {
        std::filesystem::create_directory("calendar_data", ec);
    }
    
    // Save last logged in user to file
    std::ofstream file(LAST_USER_FILE, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Failed to open last user file for writing" << std::endl;
        return;
    }
    
    // Write username
    std::string username = user.getUsername();
    size_t usernameSize = username.size();
    file.write(reinterpret_cast<const char*>(&usernameSize), sizeof(size_t));
    file.write(username.c_str(), usernameSize);
    
    // Write user role
    User::Role role = user.getRole();
    file.write(reinterpret_cast<const char*>(&role), sizeof(User::Role));
    
    file.close();
}

std::optional<User> UserManager::getLastLoggedInUser() const {
    return _lastLoggedInUser;
}

void UserManager::loadUsers() {
    // Ensure the directory exists
    std::error_code ec;
    if (!std::filesystem::exists("calendar_data", ec)) {
        std::filesystem::create_directory("calendar_data", ec);
        return; // No users to load yet
    }
    
    // Reads a size-prefixed username and a role; returns false if the data is invalid
    auto readUser = [](std::ifstream& in, std::string& username, User::Role& role) {
        size_t usernameSize = 0;
        if (!in.read(reinterpret_cast<char*>(&usernameSize), sizeof(size_t)) || usernameSize > 1024) {
            return false;
        }
        username.assign(usernameSize, ' ');
        if (!in.read(&username[0], usernameSize)) {
            return false;
        }
        int roleValue = 0;
        if (!in.read(reinterpret_cast<char*>(&roleValue), sizeof(User::Role)) ||
            roleValue < User::Role::ADMIN || roleValue > User::Role::GUEST) {
            return false;
        }
        role = static_cast<User::Role>(roleValue);
        return true;
    };

    // Try to load users data
    std::ifstream userFile(USER_DATA_FILE, std::ios::binary);
    if (userFile.is_open()) {
        size_t userCount = 0;
        if (userFile.read(reinterpret_cast<char*>(&userCount), sizeof(size_t))) {
            for (size_t i = 0; i < userCount; ++i) {
                std::string username;
                User::Role role;
                if (!readUser(userFile, username, role)) {
                    std::cerr << "Warning: user data file is corrupt; some users were not loaded." << std::endl;
                    break;
                }
                _userRoles[username] = role;
            }
        }
        userFile.close();
    }
    
    // Try to load last user data
    std::ifstream lastUserFile(LAST_USER_FILE, std::ios::binary);
    if (lastUserFile.is_open()) {
        std::string username;
        User::Role role;
        if (readUser(lastUserFile, username, role) && !username.empty()) {
            _lastLoggedInUser = User(username, role);
        }
        lastUserFile.close();
    }
}

void UserManager::saveUsers() const {
    // Ensure the directory exists
    std::error_code ec;
    if (!std::filesystem::exists("calendar_data", ec)) {
        std::filesystem::create_directory("calendar_data", ec);
    }
    
    // Save users data
    std::ofstream file(USER_DATA_FILE, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Failed to open user data file for writing" << std::endl;
        return;
    }
    
    // Write number of users
    size_t userCount = _userRoles.size();
    file.write(reinterpret_cast<const char*>(&userCount), sizeof(size_t));
    
    // Write each user
    for (const auto& [username, role] : _userRoles) {
        // Write username
        size_t usernameSize = username.size();
        file.write(reinterpret_cast<const char*>(&usernameSize), sizeof(size_t));
        file.write(username.c_str(), usernameSize);
        
        // Write role
        file.write(reinterpret_cast<const char*>(&role), sizeof(User::Role));
    }
    
    file.close();
}