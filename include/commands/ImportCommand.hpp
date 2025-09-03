#ifndef IMPORTCOMMAND_HPP
#define IMPORTCOMMAND_HPP

#include "Command.hpp"
#include "calendar/Calendar.hpp"
#include <string>
#include <memory>
#include <vector>

class ImportCommand : public Command {
private:
    Calendar& _calendar;
    std::string _importedFilePath;
    std::vector<Event> _addedEvents; // To store imported events for undo operation

public:
    ImportCommand(Calendar& calendar);
    void initializeArguments() override;
    void validateArguments() override;
    void execute() override;
    void undo() override;
    void redo() override;
    std::string getName() const override { return "import"; }
    std::string getUniqueDescription() const override { return "import infilename"; }

    std::vector<char> serialize() const override;
    void deserialize(const std::vector<char>& data, size_t offset) override;
};

#endif // IMPORTCOMMAND_HPP