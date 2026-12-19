#include "commands/ExportCommand.hpp"
#include <iostream>
#include <filesystem>
#include <fstream>

ExportCommand::ExportCommand(Calendar& calendar) : _calendar(calendar) {
    _canUndo = false; // exporting does not change the calendar
    _commandArgs = {
        {"filename", "Output filename for exported calendar (will add .ics extension if not present)", std::string(""), true, 0}
    };
}

void ExportCommand::initializeArguments() {
    // Get the filename from arguments
    std::string filename = getArgument<std::string>("filename");
    
    // Append .ics extension if not already present
    if (filename.size() < 4 || filename.substr(filename.size() - 4) != ".ics") {
        filename += ".ics";
    }
    
    _exportedFilePath = filename;
}

void ExportCommand::validateArguments() {
    // No specific validation needed for the filename
    // Could add checks for valid path characters if needed
}

void ExportCommand::execute() {
    initializeArguments();
    try {
        _calendar.exportToICalFile(_exportedFilePath);
        std::cout << "Calendar successfully exported to " << _exportedFilePath << std::endl;
    }
    catch (const std::exception& e) {
        std::cerr << "Error exporting calendar: " << e.what() << std::endl;
    }
}