#ifndef USER_MANAGER_HPP
#define USER_MANAGER_HPP

#include "calendar/User.hpp"
#include <string>
#include <map>
#include <optional>

class UserManager {
private:
    static const std::string USER_DATA_FILE;
    static const std::string LAST_USER_FILE;
    std::map<std::string, User::Role> _userRoles;
    std::optional<User> _lastLoggedInUser;

public:
    UserManager();
    
    // User account management
    void addUser(const std::string& username, User::Role role);
    bool userExists(const std::string& username) const;
    User::Role getUserRole(const std::string& username) const;

    // Last login user management
    void saveLastLoggedInUser(const User& user);
    std::optional<User> getLastLoggedInUser() const;
    
    // Persistence methods
    void loadUsers();
    void saveUsers() const;
};

#endif // USER_MANAGER_HPP