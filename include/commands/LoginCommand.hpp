#ifndef LOGINCOMMAND_HPP
#define LOGINCOMMAND_HPP

#include "Command.hpp"
#include "calendar/Calendar.hpp"
#include <string>

class LoginCommand : public Command {
private:
    Calendar& _calendar;
    std::string _username;
    User::Role _role = User::Role::USER;
    User _originalUser;

public:
    LoginCommand(Calendar& calendar);
    void initializeArguments() override;
    void validateArguments() override;
    void execute() override;
    void undo() override;
    void redo() override;
    std::string getName() const override { return "login"; }
    std::string getUniqueDescription() const override { return "login <username> [--admin]"; }

    std::vector<char> serialize() const override;
    void deserialize(const std::vector<char>& data, size_t offset) override;
};

#endif // LOGINCOMMAND_HPP
