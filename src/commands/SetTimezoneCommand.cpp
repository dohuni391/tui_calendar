#include "commands/SetTimezoneCommand.hpp"
#include <iostream>
#include <sstream>
#include <cstring>

SetTimezoneCommand::SetTimezoneCommand(Calendar& calendar) : _calendar(calendar), _newTimezoneOffset(0), _oldTimezoneOffset(calendar.getTimezoneOffset()) {
    _canUndo = true;
    _commandArgs = {
        {"offset", "Timezone offset in hours (e.g., -5 for EST, 1 for CET)", 0, true, 0}
    };
}

void SetTimezoneCommand::initializeArguments() {
    _newTimezoneOffset = getArgument<int>("offset");
    // Store the old timezone offset for undo
    _oldTimezoneOffset = _calendar.getTimezoneOffset();
    validateArguments();
}

void SetTimezoneCommand::validateArguments() {
    // timezone must be in a valid range
    if (_newTimezoneOffset < -12 || _newTimezoneOffset > 14) {
        throw std::invalid_argument("Timezone offset must be between -12 and +14 hours.");
    }
}

void SetTimezoneCommand::execute() {
    initializeArguments();
    
    // Set the new timezone offset
    _calendar.setTimezoneOffset(_newTimezoneOffset);
    
    std::cout << "Timezone offset set to " << _newTimezoneOffset << " hours." << std::endl;
}

void SetTimezoneCommand::undo() {
    // Restore the old timezone offset
    _calendar.setTimezoneOffset(_oldTimezoneOffset);
    std::cout << "Timezone offset restored to " << _oldTimezoneOffset << " hours." << std::endl;
}

void SetTimezoneCommand::redo() {
    // Re-apply the new timezone offset
    _calendar.setTimezoneOffset(_newTimezoneOffset);
    std::cout << "Timezone offset set to " << _newTimezoneOffset << " hours." << std::endl;
}

std::vector<char> SetTimezoneCommand::serialize() const {
    std::vector<char> data;
    
    // Serialize command type and size
    std::string commandType = getName();
    size_t commandTypeSize = commandType.size();
    data.resize(sizeof(size_t));
    std::memcpy(data.data(), &commandTypeSize, sizeof(size_t));
    data.insert(data.end(), commandType.begin(), commandType.end());

    // Serialize the timezone offsets with proper binary conversion
    data.resize(data.size() + 2 * sizeof(int));
    std::memcpy(data.data() + data.size() - 2 * sizeof(int), &_newTimezoneOffset, sizeof(int));
    std::memcpy(data.data() + data.size() - sizeof(int), &_oldTimezoneOffset, sizeof(int));

    return data;
}

void SetTimezoneCommand::deserialize(const std::vector<char>& data, size_t offset) {
    // Deserialize the timezone offsets
    std::memcpy(&_newTimezoneOffset, data.data() + offset, sizeof(int));
    std::memcpy(&_oldTimezoneOffset, data.data() + offset + sizeof(int), sizeof(int));
}
