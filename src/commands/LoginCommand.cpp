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

namespace {
UserManager& getUserManager() {
    static UserManager userManager;
    return userManager;
}
} // namespace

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

    UserManager& userManager = getUserManager();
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
    getUserManager().saveLastLoggedInUser(_originalUser);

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
    getUserManager().saveLastLoggedInUser(newUser);
    
    showLoginMessage(newUser);
}

std::vector<char> LoginCommand::serialize() const {
    std::vector<char> data;
    writeCommandType(data, getName());

    auto writeUser = [&data](const std::string& username, User::Role role) {
        writeSize(data, username.size());
        data.insert(data.end(), username.begin(), username.end());
        int roleValue = static_cast<int>(role);
        const char* bytes = reinterpret_cast<const char*>(&roleValue);
        data.insert(data.end(), bytes, bytes + sizeof(int));
    };

    writeUser(_username, _role);
    // The previous user is needed to undo the login after a restart
    writeUser(_originalUser.getUsername(), _originalUser.getRole());
    return data;
}

void LoginCommand::deserialize(const std::vector<char>& data, size_t offset) {
    auto readUser = [&data, &offset]() {
        size_t usernameSize = readSize(data, offset);
        if (usernameSize + sizeof(int) > data.size() - offset) {
            throw std::runtime_error("Corrupt login command data.");
        }
        std::string username(data.data() + offset, usernameSize);
        offset += usernameSize;
        int role;
        std::memcpy(&role, data.data() + offset, sizeof(int));
        offset += sizeof(int);
        if (role < User::Role::ADMIN || role > User::Role::GUEST) {
            throw std::runtime_error("Corrupt login command data: invalid role.");
        }
        return User(username, static_cast<User::Role>(role));
    };

    User newUser = readUser();
    _username = newUser.getUsername();
    _role = newUser.getRole();
    _originalUser = readUser();
}
