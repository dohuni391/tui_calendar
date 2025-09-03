#ifndef SET_TIMEZONE_COMMAND_HPP
#define SET_TIMEZONE_COMMAND_HPP

#include "Command.hpp"
#include "calendar/Calendar.hpp"
#include <string>

class SetTimezoneCommand : public Command {
private:
    Calendar& _calendar;
    int _newTimezoneOffset;
    int _oldTimezoneOffset;

public:
    SetTimezoneCommand(Calendar& calendar);
    void initializeArguments() override;
    void validateArguments() override;
    void execute() override;
    void undo() override;
    void redo() override;
    std::string getName() const override { return "settz"; }
    std::string getUniqueDescription() const override { return "settz <offset>"; }

    std::vector<char> serialize() const override;
    void deserialize(const std::vector<char>& data, size_t offset) override;
};

#endif // SET_TIMEZONE_COMMAND_HPP
