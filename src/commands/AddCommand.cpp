#include "commands/AddCommand.hpp"
#include "security/Permission.hpp"
#include "Utils.hpp"
#include <iostream>
#include <regex>
#include <sstream>
#include <algorithm>

AddCommand::AddCommand(Calendar& calendar) : _calendar(calendar), _eventToAdd(), _added(false) {
    _canUndo = true;
    _commandArgs = {
        {"title", "Event title", std::string(""), true, 0},
        {"date", "Event date/time specification", std::string(""), false, -1},
        {"description", "Event description", std::string(""), false, -1},
        {"public", "Make event public", false, false, -1},
        {"priority", "Event priority (1-9)", 0, false, -1},
        {"recur", "Recurrence Rule specification (Follows Icalendar Format)", std::string(""), false, -1}
    };
}

void AddCommand::initializeArguments() {
    std::string title = getArgument<std::string>("title");
    std::string description = getArgument<std::string>("description");
    bool isPublic = getArgument<bool>("public");
    int priority = getArgument<int>("priority");
    
    bool hasTime = false;
    std::string dateStr = getArgument<std::string>("date");
    std::pair<Date, Date> dateRange;
    if (dateStr.empty()) {
        dateRange = {Date::GetToday(), Date::GetToday()};
    } else {
        dateRange = utils::parseDateRange(dateStr, hasTime);
    }
    bool isAllDay = !hasTime;

    RecurrenceRule rrule = RecurrenceRule::fromIcalendarString(getArgument<std::string>("recur"));

    // Set the owner of the event to the current user
    _eventToAdd = Event(title, description, dateRange.first, dateRange.second, priority, isAllDay, isPublic, rrule, _calendar.getUser().getUsername(), _calendar.getTimezoneOffset());
}

void AddCommand::validateArguments() {
    //Validation is handled within the event class
}

void AddCommand::execute() {
    // Check user permissions
    if (!Permission::canAddEvent(_calendar.getUser())) {
        std::cout << "Permission denied: You don't have permission to add events." << std::endl;
        return;
    }
    
    initializeArguments();
    // Check if event already exists
    if (_calendar.isEventExists(_eventToAdd)) {
        std::cout << "Warning: An event with the same details already exists. Add anyway? (y/n): ";
        std::string choice;
        std::getline(std::cin, choice);
        if (choice != "y" && choice != "Y") {
            std::cout << "Event not added.\n";
            return;
        }
    }

    // Check if event is overlapping
    else if (_calendar.isEventOverlapping(_eventToAdd)) {
        std::cout << "Warning: This event overlaps with an existing event(s).\n";
        // List conflicting events
        auto conflicts = _calendar.getEvents([&](const Event& e) { 
            return e.isOverlapping(_eventToAdd);
        });
        for (const auto& e : conflicts) {
            std::cout << e << "\n";
        }
        // Suggest 2 nearest available slots (simple: after last conflict, before first conflict)
        std::vector<Date> suggestions;
        int duration = _eventToAdd.getDuration();
        if (!conflicts.empty()) {
            // Sort by start date
            std::sort(conflicts.begin(), conflicts.end(), [](const Event& a, const Event& b) { return a.getStartDate() < b.getStartDate(); });
            // Suggest after last conflict
            Date after = conflicts.back().getEndDate();
            Date before = conflicts.front().getStartDate();
            suggestions.push_back(after);
            suggestions.push_back(before - duration);
        }
        std::cout << "Available slots:\n";
        for (size_t i = 0; i < suggestions.size(); ++i) {
            std::cout << (i+1) << ") " << suggestions[i].toString("YYYY-MM-DD");
            if (!_eventToAdd.isAllDay()) {
                std::cout << " " << suggestions[i].toString("HH:MM") << "-";
                Date endSlot = suggestions[i] + _eventToAdd.getDuration();
                std::cout << endSlot.toString("HH:MM");
            }
            std::cout << "\n";
        }
        std::cout << "Options: [S]kip [A]dd anyway [R]eschedule to [1-2]: ";
        std::string choice;
        std::getline(std::cin, choice);
        if (choice == "S" || choice == "s") {
            std::cout << "Event not added.\n";
            return;
        } else if (choice == "A" || choice == "a") {
            // continue
        } else if ((choice == "R" || choice == "r") && !suggestions.empty()) {
            std::cout << "Enter slot number: ";
            std::getline(std::cin, choice);
            int idx = utils::parseInt(choice);
            if (idx >= 1 && idx <= (int)suggestions.size()) {
                _eventToAdd.setStartDate(suggestions[idx-1]);
                _eventToAdd.setEndDate(suggestions[idx-1] + duration);
            } else {
                std::cout << "Invalid slot. Skipping.\n";
                return;
            }
        } else if (choice == "1" || choice == "2") {
            int idx = utils::parseInt(choice);
            if (idx >= 1 && idx <= (int)suggestions.size()) {
                _eventToAdd.setStartDate(suggestions[idx-1]);
                _eventToAdd.setEndDate(suggestions[idx-1] + duration);
            } else {
                std::cout << "Invalid slot. Event not added.\n";
                return;
            }
        } else {
            std::cout << "Invalid option. Event not added.\n";
            return;
        }
    }
    _calendar.addEvent(std::make_unique<Event>(_eventToAdd));
    _added = true;
    std::cout << "Event added: " << _eventToAdd.getTitle() << "\n";
}

void AddCommand::undo() {
    if (!_added) { return; }
    _calendar.removeEvent(_eventToAdd);
    _added = false;
    std::cout << "Undo: Event removed.\n";
}
void AddCommand::redo() {
    if (_added) { return; }
    _calendar.addEvent(std::make_unique<Event>(_eventToAdd));
    _added = true;
    std::cout << "Redo: Event re-added.\n";
}

std::vector<char> AddCommand::serialize() const {
    std::vector<char> data;

    // Serialize command type and size
    std::string commandType = getName();
    size_t commandTypeSize = commandType.size();
    data.resize(sizeof(size_t));
    std::memcpy(data.data(), &commandTypeSize, sizeof(size_t));
    data.insert(data.end(), commandType.begin(), commandType.end());

    // Serialize the boolean _added
    data.push_back(_added ? 1 : 0);

    // Serialize the event
    auto eventData = _eventToAdd.toBinary();
    data.insert(data.end(), eventData.begin(), eventData.end());
    
    return data;
}

void AddCommand::deserialize(const std::vector<char>& data, size_t offset) {
    // Deserialize the boolean _added
    _added = data[offset] == 1;
    offset += 1;
    
    // Deserialize the event
    auto eventData = std::vector<char>(data.begin() + offset, data.begin() + offset + sizeof(Event));
    _eventToAdd = Event::fromBinary(eventData);
}