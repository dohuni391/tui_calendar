#ifndef COMMAND_HPP
#define COMMAND_HPP

#include "calendar/Calendar.hpp"
#include <string>
#include <vector>
#include <memory>
#include <map>
#include <functional>
#include <variant>
#include <typeindex>
#include <cstring>

using ArgumentValue = std::variant<std::string, int, bool>;

struct ArgumentDefinition {
    std::string name;
    std::string description;
    ArgumentValue defaultValue;
    bool isRequired;
    int position; // Position in the command line arguments (-1 for non-positioned, 0 for first, etc.)
};

class Command {
protected:
    bool _canUndo = false;
    std::vector<ArgumentDefinition> _commandArgs; // List of command arguments
    std::map<std::string, ArgumentValue> _parsedArgs; // Parsed arguments

private:
    void categorizeArguments(const std::vector<std::string>& args, std::vector<std::string>& positionalArgs, std::map<std::string, std::string>& namedArgs) const;
    void parsePositionalArguments(const std::vector<std::string>& args);
    void parseNamedArguments(const std::map<std::string, std::string>& namedArgs);
    void setDefaultValues();
    ArgumentValue convertToArgumentValue(const std::string& name, const std::string& value) const;
    void storeArgument(const std::string& name, const std::string& value);

protected:
    // Binary helpers for command (de)serialization. Events are stored with a size prefix
    // so they can be read back without knowing their length in advance.
    static void writeEvent(std::vector<char>& data, const Event& event);
    static Event readEvent(const std::vector<char>& data, size_t& offset);
    static void writeSize(std::vector<char>& data, size_t value);
    static size_t readSize(const std::vector<char>& data, size_t& offset);
    static void writeCommandType(std::vector<char>& data, const std::string& commandType);

public:
    virtual ~Command() = default;
    void parseArguments(const std::vector<std::string>& args);
    
    template<typename T>
    T getArgument(const std::string& name) const {
        auto it = _parsedArgs.find(name);
        if (it != _parsedArgs.end()) {
            try {
                if (std::holds_alternative<T>(it->second)) {
                    return std::get<T>(it->second);
                }
            } catch (const std::bad_variant_access&) {
                throw std::invalid_argument("Argument type mismatch for: " + name);
            }
        }
        throw std::invalid_argument("Argument not found: " + name);
    }
    virtual void initializeArguments() = 0;
    virtual void validateArguments() = 0;
    virtual void execute() = 0;
    virtual void undo() = 0;
    virtual void redo() = 0;
    virtual std::string getName() const = 0;
    virtual std::string getUniqueDescription() const = 0;
    std::string getDescription() const;
    bool canUndo() const { return _canUndo; }

    virtual std::vector<char> serialize() const = 0;
    virtual void deserialize(const std::vector<char>& data, size_t offset) = 0;
};

class CommandHistory {
public:
    // File path for command history
    static const std::string HISTORY_FILE;
private:
    std::vector<std::unique_ptr<Command>> _history;
    std::vector<std::unique_ptr<Command>> _redoStack;
    size_t _currentIndex = -1;
    Calendar& _calendar;  // Reference to calendar for deserialization


public:
    CommandHistory(Calendar& calendar) : _history(), _redoStack(), _currentIndex(static_cast<size_t>(-1)), _calendar(calendar) {}

    void executeCommand(std::unique_ptr<Command> command);
    bool undo();
    bool redo();
    void clear();

    void addToHistory(std::unique_ptr<Command> command) {
        _history.push_back(std::move(command));
        _currentIndex = _history.size() - 1;
    }

    void addToRedoStack(std::unique_ptr<Command> command) {
        _redoStack.push_back(std::move(command));
        _currentIndex = _history.size() - 1;
    }

    // Save command history to a file
    void save() const;
    
    // Get raw command history vector (for testing and debugging)
    const std::vector<std::unique_ptr<Command>>& getHistory() const { return _history; }
    const std::vector<std::unique_ptr<Command>>& getRedoStack() const { return _redoStack; }
};

class CommandRegistry {
private:
    std::map<std::string, std::function<std::unique_ptr<Command>()>> _commands;

public:
    CommandRegistry() = default;

    void registerCommand(const std::string& name, std::function<std::unique_ptr<Command>()> creator);
    std::unique_ptr<Command> createCommand(const std::string& name);
    std::unique_ptr<Command> createCommandFromBinary(const std::vector<char>& data);
    void listCommands() const;
};

class CommandLineInterface {
private:
    Calendar& _calendar;
    CommandRegistry _registry;
    CommandHistory _history;
    
public:
    CommandLineInterface(Calendar& calendar);

    void processCommand(const std::string& input);

    const CommandRegistry& getRegistry() const;
    const CommandHistory& getHistory() const;

    void loadCommandHistory();
};

#endif // COMMAND_HPP