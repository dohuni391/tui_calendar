#include "commands/Command.hpp"
#include "commands/ViewCommand.hpp"
#include "commands/AddCommand.hpp"
#include "commands/RemoveCommand.hpp"
#include "commands/EditCommand.hpp"
#include "commands/LoginCommand.hpp"
#include "commands/ExportCommand.hpp"
#include "commands/ImportCommand.hpp"
#include "commands/SetTimezoneCommand.hpp"
#include "Utils.hpp"

#include <iostream>
#include <sstream>
#include <vector>
#include <string>
#include <memory>
#include <map>
#include <functional>
#include <cctype>
#include <regex>
#include <fstream>
#include <filesystem>
#include <cstring> // For std::memcpy

// Define static constant
const std::string CommandHistory::HISTORY_FILE = "calendar_data/command_history.bin";

// Command implementations
void Command::categorizeArguments(const std::vector<std::string>& args, std::vector<std::string>& positionalArgs, std::map<std::string, std::string>& namedArgs) const {
    for (const auto& arg : args) {
        if (arg.starts_with("--")) {
            // Handle named argument
            size_t equalPos = arg.find('=');
            if (equalPos != std::string::npos) {
                std::string name = arg.substr(2, equalPos - 2);
                std::string value = arg.substr(equalPos + 1);
                namedArgs[name] = value;
            } else {
                namedArgs[arg.substr(2)] = "true"; // Default to true if no value is provided
            }
        } else {
            // Handle positional argument
            positionalArgs.push_back(arg);
        }
    }
}
void Command::parsePositionalArguments(const std::vector<std::string>& args) {
    int currentPos = 0; 
    // Process valid positional arguments
    for (const auto& argDef : _commandArgs) {
        if (argDef.position >= 0 && static_cast<size_t>(argDef.position) < args.size()) {
            storeArgument(argDef.name, args[argDef.position]);
            currentPos++;
        }
    }

    // Check for extra positional arguments
    if (currentPos < args.size()) {
        throw std::invalid_argument("Too many positional arguments provided.");
    }
}
void Command::parseNamedArguments(const std::map<std::string, std::string>& namedArgs) {
    for (const auto& [name, value] : namedArgs) {
        bool found = false;
        for (const auto& argDef : _commandArgs) {
            if (argDef.name == name) {
                storeArgument(name, value);
                found = true;
                break;
            }
        }
        if (!found) {
            throw std::invalid_argument("Unknown argument: --" + name);
        }
    }
}

void Command::setDefaultValues() {
    for (const auto& argDef : _commandArgs) {
        if (_parsedArgs.find(argDef.name) == _parsedArgs.end() && !argDef.isRequired) {
            _parsedArgs[argDef.name] = argDef.defaultValue;
        }

        if (argDef.isRequired && _parsedArgs.find(argDef.name) == _parsedArgs.end()) {
            throw std::invalid_argument("Missing required argument: " + argDef.name);
        }
    }
}

ArgumentValue Command::convertToArgumentValue(const std::string& name, const std::string& value) const {
    // Find the argument definition to get its type
    auto it = std::find_if(_commandArgs.begin(), _commandArgs.end(), [&name](const ArgumentDefinition& def) { return def.name == name; });
    
    if (it == _commandArgs.end()) {
        throw std::invalid_argument("Unknown argument: " + name);
    }

    // Get the expected type from the default value
    const ArgumentValue& defaultValue = it->defaultValue;

    if (std::holds_alternative<int>(defaultValue)) {
        return utils::parseInt(value);
    } else if (std::holds_alternative<bool>(defaultValue)) {
        return utils::parseBool(value);
    } else if (std::holds_alternative<std::string>(defaultValue)) {
        return value; // Value is already a string, no conversion needed.
    } else {
        // This case would be reached if the variant is valueless_by_exception
        // or if ArgumentValue's definition changes without updating this logic.
        throw std::logic_error("Internal error: Default value for argument '" + name + "' has an unexpected type or state.");
    }
}
void Command::storeArgument(const std::string& name, const std::string& value) {
    _parsedArgs[name] = convertToArgumentValue(name, value);
}

void Command::parseArguments(const std::vector<std::string>& args) {
    _parsedArgs.clear();
    std::vector<std::string> positionalArgs;
    std::map<std::string, std::string> namedArgs;

    //Categorize arguments into positional and named
    categorizeArguments(args, positionalArgs, namedArgs);
    parsePositionalArguments(positionalArgs);
    parseNamedArguments(namedArgs);
    
    //Set defaults for missing optional arguments
    setDefaultValues();
}

std::string Command::getDescription() const {
    std::stringstream ss;
    ss << getUniqueDescription(); 

    for (const auto& argDef : _commandArgs) {
        ss << "\n--" << argDef.name;
        if (!argDef.description.empty()) {
            ss << " " << argDef.description;
        }
    }
    return ss.str();
}

// CommandHistory implementations
void CommandHistory::executeCommand(std::unique_ptr<Command> command) {
    if (!command->canUndo()) { return; }
    _history.push_back(std::move(command));
    _currentIndex = _history.size() - 1; // Update current index to the last element
    _redoStack.clear();                  // A new command clears the redo stack
}
bool CommandHistory::undo() {
    if (_history.empty()) {
        return false;
    }
    
    std::unique_ptr<Command> commandToUndo = std::move(_history.back());
    _history.pop_back();
    
    commandToUndo->undo();
    _redoStack.push_back(std::move(commandToUndo));

    if (_history.empty()) {
        _currentIndex = static_cast<size_t>(-1);
    } else {
        _currentIndex = _history.size() - 1;
    }
    return true;
}
bool CommandHistory::redo() {
    if (_redoStack.empty()) {
        return false;
    }
    std::unique_ptr<Command> commandToRedo = std::move(_redoStack.back());
    _redoStack.pop_back();
    
    commandToRedo->redo();
    _history.push_back(std::move(commandToRedo));
    _currentIndex = _history.size() - 1;
    return true;
}
void CommandHistory::clear() {
    _history.clear();
    _redoStack.clear();
    _currentIndex = static_cast<size_t>(-1);
}

// Implementation of save and load methods for CommandHistory
void CommandHistory::save() const {
    std::ofstream outfile(HISTORY_FILE, std::ios::binary);
    if (!outfile) {
        throw std::runtime_error("Failed to open command history file for writing.");
    }

    size_t historySize = _history.size();
    outfile.write(reinterpret_cast<const char*>(&historySize), sizeof(historySize));

    for (const auto& command : _history) {
        // Serialize each command
        auto data = command->serialize();
        size_t dataSize = data.size();
        outfile.write(reinterpret_cast<const char*>(&dataSize), sizeof(dataSize));
        outfile.write(data.data(), dataSize);
    }

    size_t redoStackSize = _redoStack.size();
    outfile.write(reinterpret_cast<const char*>(&redoStackSize), sizeof(redoStackSize));
    for (const auto& command : _redoStack) {
        // Serialize each command in redo stack
        auto data = command->serialize();
        size_t dataSize = data.size();
        outfile.write(reinterpret_cast<const char*>(&dataSize), sizeof(dataSize));
        outfile.write(data.data(), dataSize);
    }
    outfile.close();
}

// CommandRegistry implementations
void CommandRegistry::registerCommand(const std::string& name, std::function<std::unique_ptr<Command>()> creator) {
    _commands[name] = creator;
}
std::unique_ptr<Command> CommandRegistry::createCommand(const std::string& name) {
    auto it = _commands.find(name);
    if (it != _commands.end()) {
        return it->second(); // Calls the creator function
    }
    return nullptr;
}
std::unique_ptr<Command> CommandRegistry::createCommandFromBinary(const std::vector<char>& data) {
    if (data.empty()) return nullptr;
    // Deserialize the command type
    size_t commandTypeSize;
    std::memcpy(&commandTypeSize, data.data(), sizeof(size_t));
    std::string commandType(data.data() + sizeof(size_t), commandTypeSize);
    size_t dataOffset = sizeof(size_t) + commandTypeSize;

    auto it = _commands.find(commandType);
    if (it == _commands.end()) return nullptr;

    auto command = it->second();
    command->deserialize(data, dataOffset);
    return command;
}
void CommandRegistry::listCommands() const {
    for (const auto& pair : _commands) {
        auto commandInstance = pair.second(); // Create a temporary command to get its description
        if (commandInstance) {
            std::cout << pair.first << ": " << commandInstance->getDescription() << "\n" << std::endl;
        } else {
            // This case should ideally not happen if creators are valid
            std::cout << pair.first << ": <Error creating command for description>" << std::endl;
        }
    }
}

// CommandLineInterface implementations
CommandLineInterface::CommandLineInterface(Calendar& calendar) : _calendar(calendar), _history(calendar) {
    // Register commands
    _registry.registerCommand("view", [this]() { return std::make_unique<ViewCommand>(_calendar); });
    _registry.registerCommand("add", [this]() { return std::make_unique<AddCommand>(_calendar); });
    _registry.registerCommand("remove", [this]() { return std::make_unique<RemoveCommand>(_calendar); });
    _registry.registerCommand("edit", [this]() { return std::make_unique<EditCommand>(_calendar); });
    _registry.registerCommand("login", [this]() { return std::make_unique<LoginCommand>(_calendar); });
    _registry.registerCommand("export", [this]() { return std::make_unique<ExportCommand>(_calendar); });
    _registry.registerCommand("import", [this]() { return std::make_unique<ImportCommand>(_calendar); });
    _registry.registerCommand("settz", [this]() { return std::make_unique<SetTimezoneCommand>(_calendar); });
    
    // Load command history
    loadCommandHistory();
}

void CommandLineInterface::processCommand(const std::string& input) {
    std::vector<std::string> args;
    std::string currentArg;
    bool inQuotes = false;

    for (char c : input) {
        if (c == '"') {
            inQuotes = !inQuotes;
            continue; // Skip adding the quote character itself to the argument
        }

        if (isspace(c) && !inQuotes) {
            if (!currentArg.empty()) {
                args.push_back(currentArg);
                currentArg.clear();
            }
            // Skip the space character itself by not adding to currentArg in this branch
        } else {
            currentArg += c; // Add character if not a delimiter space, or if inside quotes
        }
    }

    if (!currentArg.empty()) { // Add the last argument if any
        args.push_back(currentArg);
    }

    if (args.empty()) {
        return;
    }

    std::string commandName = args[0];
    std::vector<std::string> commandArgs(args.begin() + 1, args.end());

    if (commandName == "help") {
        _registry.listCommands();
        return;
    }
    
    if (commandName == "undo") {
        if (!_history.undo()) {
            std::cout << "No command to undo or undo failed." << std::endl;
        } else {
            // Save command history after successful undo
            _history.save();
        }
        return;
    }

    if (commandName == "redo") {
        if (!_history.redo()) {
            std::cout << "No command to redo or redo failed." << std::endl;
        } else {
            // Save command history after successful redo
            _history.save();
        }
        return;
    }

    auto command = _registry.createCommand(commandName);
    if (!command) {
        std::cout << "Unknown command: " << commandName << std::endl;
        return;
    }
    
    try {
        command->parseArguments(commandArgs);
        command->execute();
        _history.executeCommand(std::move(command));
        
        // Save command history
        _history.save();
        
        // Save calendar to user-specific file
        if (_calendar.getUser().getRole() != User::Role::GUEST) {
            _calendar.saveToBinaryFile();
        }
    } catch (const std::exception& e) {
        std::cout << "Error executing command " << commandName << ": " << e.what() << std::endl;
    }
}

const CommandRegistry& CommandLineInterface::getRegistry() const {
    return _registry;
}
const CommandHistory& CommandLineInterface::getHistory() const {
    return _history;
}

void CommandLineInterface::loadCommandHistory() {
    std::ifstream infile(CommandHistory::HISTORY_FILE, std::ios::binary);
    if (!infile) {
        return;
    }

    _history.clear();

    size_t historySize;
    infile.read(reinterpret_cast<char*>(&historySize), sizeof(historySize));
    for (size_t i = 0; i < historySize; ++i) {
        // Read the size of the command data
        size_t dataSize;
        infile.read(reinterpret_cast<char*>(&dataSize), sizeof(dataSize));

        // Read the command data
        std::vector<char> data(dataSize);
        infile.read(data.data(), dataSize);

        if (data.empty()) {
            continue;
        }

        if (auto command = _registry.createCommandFromBinary(data)) {
            _history.addToHistory(std::move(command));
        } else {
            throw std::runtime_error("Failed to create command from binary data.");
        }
    }

    size_t redoStackSize;
    infile.read(reinterpret_cast<char*>(&redoStackSize), sizeof(redoStackSize));
    for (size_t i = 0; i < redoStackSize; ++i) {
        // Read the size of the command data
        size_t dataSize;
        infile.read(reinterpret_cast<char*>(&dataSize), sizeof(dataSize));

        // Read the command data
        std::vector<char> data(dataSize);
        infile.read(data.data(), dataSize);

        if (auto command = _registry.createCommandFromBinary(data)) {
            _history.addToRedoStack(std::move(command));
        } else {
            throw std::runtime_error("Failed to create command from binary data.");
        }
    }
    infile.close();
}