#ifndef ADDCOMMAND_HPP
#define ADDCOMMAND_HPP

#include "Command.hpp"
#include "calendar/Calendar.hpp"
#include <string>
#include <memory>

class AddCommand : public Command {
private:
    Calendar& _calendar;
    Event _eventToAdd;
    bool _added = false;

public:
    AddCommand(Calendar& calendar);
    void initializeArguments() override;
    void validateArguments() override;
    void execute() override;
    void undo() override;
    void redo() override;
    std::string getName() const override { return "add"; }
    std::string getUniqueDescription() const override { return "add \"Title\" [options]"; };

    std::vector<char> serialize() const override;
    void deserialize(const std::vector<char>& data, size_t offset) override;
};

#endif // ADDCOMMAND_HPP
