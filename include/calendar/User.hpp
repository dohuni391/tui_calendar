#ifndef USER_HPP
#define USER_HPP

#include <string>

class User {
public:
    enum Role {
        ADMIN,
        USER,
        GUEST
    };
private:
    std::string _username;
    Role _role;
public:
    User(const std::string& username, Role role = GUEST)
        : _username(username), _role(role) {}

    std::string getUsername() const { return _username; }
    Role getRole() const { return _role; }

    void setUsername(const std::string& username) { _username = username; }
    void setRole(Role role) { _role = role; }
};

#endif // USER_HPP