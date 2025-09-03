#ifndef EXPORTCOMMAND_HPP
#define EXPORTCOMMAND_HPP

#include "Command.hpp"
#include "calendar/Calendar.hpp"
#include <string>
#include <memory>

class ExportCommand : public Command {
private:
    Calendar& _calendar;
    std::string _exportedFilePath; // To store the path for undo/redo operations

public:
    ExportCommand(Calendar& calendar);
    void initializeArguments() override;
    void validateArguments() override;
    void execute() override;
    void undo() override {};
    void redo() override {};
    std::string getName() const override { return "export"; }
    std::string getUniqueDescription() const override { return "export outfilename"; }

    std::vector<char> serialize() const override { return {}; };
    void deserialize(const std::vector<char>& data, size_t offset) override {};
};

#endif // EXPORTCOMMAND_HPP