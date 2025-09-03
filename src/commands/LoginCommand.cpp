#include "commands/LoginCommand.hpp"
#include "security/UserManager.hpp"
#include <iostream>
#include <filesystem>
#include <cstring>
#include <vector>

LoginCommand::LoginCommand(Calendar& calendar) : _calendar(calendar), _originalUser(calendar.getUser()) {
    _canUndo = true;
    _commandArgs = {
        {"username", "Username to login as", std::string(""), true, 0},
        {"admin", "Login as admin", false, false, -1},
        {"guest", "Login as guest", false, false, -1},
    };
}

void LoginCommand::initializeArguments() {
    _username = getArgument<std::string>("username");
    bool isAdmin = getArgument<bool>("admin");
    bool isGuest = getArgument<bool>("guest");
    if (isAdmin && isGuest) {
        throw std::invalid_argument("Cannot specify both --admin and --guest");
    }

    _role = isAdmin ? User::Role::ADMIN : (isGuest ? User::Role::GUEST : User::Role::USER);
    _originalUser = _calendar.getUser(); // Save current user for undo
    validateArguments();
}

void LoginCommand::validateArguments() {
    if (_username.empty()) {
        throw std::invalid_argument("Username cannot be empty");
    }

    if (_username == _originalUser.getUsername()) {
        throw std::invalid_argument("Already logged in as " + _originalUser.getUsername());
    }
}

void showLoginMessage(const User& user) {
    std::cout << "Logged in as " << user.getUsername();
    if (user.getRole() == User::Role::ADMIN) {
        std::cout << " (Admin)";
    } else if (user.getRole() == User::Role::GUEST) {
        std::cout << " (Guest)";
    }
    std::cout << std::endl;
}

void LoginCommand::execute() {
    initializeArguments();

    static UserManager userManager;  // Create or get the user manager
    // Check if user exists and get their role if they do
    if (userManager.userExists(_username)) {
        _role = userManager.getUserRole(_username);
    }
    if (_role != User::Role::GUEST) {
        userManager.addUser(_username, _role);
    }

    // Create new user with the determined role
    User newUser(_username, _role);
    
    // Save this user as the last logged in user
    userManager.saveLastLoggedInUser(newUser);
    _calendar.setUser(newUser);
    
    showLoginMessage(newUser);
}

void LoginCommand::undo() {
    // Save current user
    User currentUser = _calendar.getUser();
    
    _calendar.setUser(_originalUser);

    // Save the current user for redo
    _username = currentUser.getUsername();
    _role = currentUser.getRole();
    
    std::cout << "Logged out from " << currentUser.getUsername() << std::endl;
}

void LoginCommand::redo() {
    // Save current user as original for potential future undo
    _originalUser = _calendar.getUser();
    
    User newUser(_username, _role);
    
    _calendar.setUser(newUser);
    
    showLoginMessage(newUser);
}

std::vector<char> LoginCommand::serialize() const {
    std::vector<char> data;

    // Serialize command type and size
    std::string commandType = getName();
    size_t commandTypeSize = commandType.size();
    data.resize(sizeof(size_t));
    std::memcpy(data.data(), &commandTypeSize, sizeof(size_t));
    data.insert(data.end(), commandType.begin(), commandType.end());

    // Serialize the username
    size_t usernameSize = _username.size();
    size_t currentSize = data.size();
    data.resize(currentSize + sizeof(size_t));
    std::memcpy(data.data() + currentSize, &usernameSize, sizeof(size_t));
    data.insert(data.end(), _username.begin(), _username.end());
    
    // Serialize the role
    int role = static_cast<int>(_role);
    currentSize = data.size();
    data.resize(currentSize + sizeof(int));
    std::memcpy(data.data() + currentSize, &role, sizeof(int));
    
    return data;
}

void LoginCommand::deserialize(const std::vector<char>& data, size_t offset) {
    // Deserialize the username
    size_t usernameSize;
    std::memcpy(&usernameSize, data.data() + offset, sizeof(size_t));
    offset += sizeof(size_t);
    _username = std::string(data.data() + offset, usernameSize);
    offset += usernameSize;

    // Deserialize the role
    int role;
    std::memcpy(&role, data.data() + offset, sizeof(int));
    _role = static_cast<User::Role>(role);
}