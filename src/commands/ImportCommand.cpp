#include "commands/ImportCommand.hpp"
#include "security/Permission.hpp"
#include <iostream>
#include <filesystem>
#include <fstream>
#include <algorithm>

ImportCommand::ImportCommand(Calendar& calendar) : _calendar(calendar) {
    _canUndo = true;
    _commandArgs = {
        {"filename", "Input filename to import calendar data from (will add .ics extension if not present)", std::string(""), true, 0}
    };
}

void ImportCommand::initializeArguments() {
    // Get the filename from arguments
    std::string filename = getArgument<std::string>("filename");
    
    // Append .ics extension if not already present
    if (filename.size() < 4 || filename.substr(filename.size() - 4) != ".ics") {
        filename += ".ics";
    }
    
    _importedFilePath = filename;
    validateArguments();
}

void ImportCommand::validateArguments() {
    // Check if file exists
    if (!std::filesystem::exists(_importedFilePath)) {
        throw std::runtime_error("Import file does not exist: " + _importedFilePath);
    }
}

void ImportCommand::execute() {
    initializeArguments();
    // Check user permissions
    if (!Permission::canAddEvent(_calendar.getUser())) {
        std::cout << "Permission denied: You don't have permission to import events." << std::endl;
        return;
    }

    try {
        std::ifstream infile(_importedFilePath);
        if (!infile.is_open()) {
            throw std::runtime_error("Could not open file for reading");
        }

        std::string line;
        std::string eventBuffer;
        bool inEvent = false;
        
        while (std::getline(infile, line)) {
            if (line.find("BEGIN:VEVENT") != std::string::npos) {
                eventBuffer = line + "\n";
                inEvent = true;
            } 
            else if (inEvent && line.find("END:VEVENT") != std::string::npos) {
                eventBuffer += line + "\n";
                inEvent = false;
                
                // Parse the event
                Event importedEvent = Event::fromIcalendarString(eventBuffer);
                importedEvent.setOwnerUsername(_calendar.getUser().getUsername());
                
                // Check if the event already exists
                if (_calendar.isEventExists(importedEvent)) {
                    std::cout << "Duplicate event found: " << importedEvent << std::endl;
                    std::cout << "Add anyway? (y/n): ";
                    
                    std::string response;
                    std::getline(std::cin, response);
                    
                    if (response != "y" && response != "Y") {
                        std::cout << "Skipping event." << std::endl;
                        continue;
                    }
                }
                _addedEvents.push_back(importedEvent);

                // Add to calendar
                _calendar.addEvent(std::make_unique<Event>(importedEvent));
                std::cout << "Imported: " << importedEvent.getTitle() << std::endl;
            }
            else if (inEvent) {
                eventBuffer += line + "\n";
            }
        }
        
        std::cout << "Import completed. " << _addedEvents.size() << " events imported." << std::endl;
        infile.close();
    }
    catch (const std::exception& e) {
        std::cerr << "Error importing calendar: " << e.what() << std::endl;
    }
}

void ImportCommand::undo() {
    // For undo, we remove all events that were added during import
    for (const auto& event : _addedEvents) {
        _calendar.removeEvent(event);
    }
    
    std::cout << "Undone: Removed " << _addedEvents.size() << " imported events." << std::endl;
}

void ImportCommand::redo() {
    // For redo, we add back all the events
    for (const auto& event : _addedEvents) {
        _calendar.addEvent(std::make_unique<Event>(event));
    }
    
    std::cout << "Redone: Added back " << _addedEvents.size() << " imported events." << std::endl;
}

std::vector<char> ImportCommand::serialize() const {
    std::vector<char> data;

    // Serialize command type and size
    std::string commandType = getName();
    size_t commandTypeSize = commandType.size();
    data.resize(sizeof(size_t));
    std::memcpy(data.data(), &commandTypeSize, sizeof(size_t));
    data.insert(data.end(), commandType.begin(), commandType.end());

    // Serialize the _addedEvents vector
    size_t numEvents = _addedEvents.size();
    size_t currentSize = data.size();
    data.resize(currentSize + sizeof(size_t));
    std::memcpy(data.data() + currentSize, &numEvents, sizeof(size_t));

    // Serialize each event
    for (const auto& event : _addedEvents) {
        auto eventData = event.toBinary();
        data.insert(data.end(), eventData.begin(), eventData.end());
    }

    return data;
}

void ImportCommand::deserialize(const std::vector<char>& data, size_t offset) {
    // Deserialize the _addedEvents vector
    size_t numEvents;
    std::memcpy(&numEvents, data.data() + offset, sizeof(size_t));
    offset += sizeof(size_t);
    
    _addedEvents.clear();
    for (size_t i = 0; i < numEvents; ++i) {
        // Copy all remaining data for the event to process
        auto eventData = std::vector<char>(data.begin() + offset, data.end());
        
        // Create the event and add it
        Event event = Event::fromBinary(eventData);
        _addedEvents.push_back(event);
        
        // Calculate how many bytes the event data used by serializing it again
        auto serializedEvent = event.toBinary();
        offset += serializedEvent.size();
    }
}