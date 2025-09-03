#include "commands/RemoveCommand.hpp"
#include "Utils.hpp"
#include "security/Permission.hpp"
#include <iostream>
#include <algorithm>
#include <cctype>

RemoveCommand::RemoveCommand(Calendar& calendar) : _calendar(calendar) {
    _canUndo = true;
    _commandArgs = {
        {"title", "Event title (partial match, case-insensitive)", std::string(""), true, 0},
        {"date", "Event date/time specification", std::string(""), false, -1}
    };
}

void RemoveCommand::initializeArguments() {
    _title = getArgument<std::string>("title");
    // Change to all lowercase for case-insensitive search
    std::transform(_title.begin(), _title.end(), _title.begin(), ::tolower);

    std::string dateStr = getArgument<std::string>("date");
    bool hasTime = false;
    if (dateStr.empty()) {
        _hasDateRange = false;
        _dateRange = {Date::GetToday(), Date::GetToday()};
    } else {
        _hasDateRange = true;
        _dateRange = utils::parseDateRange(dateStr, hasTime);
    }

    validateArguments();
}

void RemoveCommand::validateArguments() {
    if (_title.empty()) {
        throw std::invalid_argument("Title is required for remove command");
    }
}

std::vector<Date> RemoveCommand::getOccurrencesInRange(const Event& event) const {
    std::vector<Date> occurrences;
    
    // Get all recurrence dates
    std::vector<Date> allOccurrences = event.getRecurrenceDates();

    if (!_hasDateRange) {
        return allOccurrences;
    }
    
    // Filter to only those in our range
    for (const auto& date : allOccurrences) {
        Date startDate = date;
        Date endDate = date + event.getDuration();
        if (utils::isInViewRange(_dateRange.first, _dateRange.second, startDate, endDate, event.isAllDay())) {
            occurrences.push_back(date);
        }
    }
    
    return occurrences;
}

std::vector<Event> RemoveCommand::getMatchingEvents() const {
    auto baseEvents = _calendar.getEvents([&](const Event& e) {
        std::string eventTitle = e.getTitle();
        std::transform(eventTitle.begin(), eventTitle.end(), eventTitle.begin(), ::tolower);

        // Check if user has permission to remove this event
        User eventOwner(e.getOwnerUsername(), User::Role::USER); // Create a temp user for permission check
        bool hasPermission = Permission::canRemoveEvent(_calendar.getUser(), eventOwner);

        return eventTitle.find(_title) != std::string::npos && hasPermission;
    });

    std::vector<Event> result;
    
    for (const auto& event : baseEvents) {
        if (event.getRecurrenceRule().getFrequency() == RecurrenceRule::Frequency::NONE) {
            if (!_hasDateRange || utils::isInViewRange(_dateRange.first, _dateRange.second, event.getStartDate(), event.getEndDate(), event.isAllDay())) {
                result.push_back(event);    
            }
        } else {
            // Recurring event - get occurrences in view range
            auto occurrences = getOccurrencesInRange(event);
            for (const Date& date : occurrences) {
                Event occurrence(event);
                occurrence.setStartDate(date);
                occurrence.setEndDate(date + event.getDuration());
                result.push_back(occurrence);
            }
        }
    }
    
    // Sort all events chronologically and by priority
    std::sort(result.begin(), result.end(), [](const Event& a, const Event& b) {
        if (a.getStartDate() != b.getStartDate()) {
            return a.getStartDate() < b.getStartDate();
        }
        int prioA = a.getPriority();
        int prioB = b.getPriority();

        if (prioA == 0 && prioB != 0) {
            return false; // 'a' (priority 0) comes after 'b' (priority 1-9)
        }
        if (prioA != 0 && prioB == 0) {
            return true;  // 'a' (priority 1-9) comes before 'b' (priority 0)
        }

        return prioA < prioB;
    });

    return result;
}

void RemoveCommand::execute() {
    // Check user permissions
    if (_calendar.getUser().getRole() == User::Role::GUEST) {
        std::cout << "Permission denied: Guest users cannot remove events." << std::endl;
        return;
    }
    
    initializeArguments();

    // Find matching events
    auto events = getMatchingEvents();

    if (events.empty()) {
        std::cout << "No matching events found.\n";
        return;
    }

    // List matches
    std::cout << "Found " << events.size() << " event(s)" << ":\n";
    int idx = 1;
    for (const auto& e : events) {
        std::cout << idx << ") " << e << "\n";
        ++idx;
    }

    std::cout << "Remove: [1-" << events.size() << "]/[A]ll/[N]one: ";
    std::string choice;
    std::getline(std::cin, choice);
    if (choice == "N" || choice == "n" || choice == "none" || choice.empty()) {
        std::cout << "No events removed.\n";
        return;
    }
    std::vector<Event> toRemove;
    if (choice == "A" || choice == "a" || choice == "all") {
        std::cout << "Remove ALL " << events.size() << " matching events? [y/N]: ";
        std::string confirm;
        std::getline(std::cin, confirm);
        if (confirm != "y" && confirm != "Y") {
            std::cout << "No events removed.\n";
            return;
        }
        toRemove = events;
    } else {
        int sel = 0;
        try {
            sel = utils::parseInt(choice);
        } catch (...) {
            std::cout << "Invalid selection. No events removed.\n";
            return;
        }
        if (sel < 1 || sel > (int)events.size()) {
            std::cout << "Invalid selection. No events removed.\n";
            return;
        }
        const Event& selected = events[sel - 1];
        // Not recurring, just confirm
        std::cout << "Removing " << selected;
        std::cout << "? [y/N]: ";
        std::string confirm;
        std::getline(std::cin, confirm);
        if (confirm != "y" && confirm != "Y") {
            std::cout << "No events removed.\n";
            return;
        }
        toRemove.push_back(selected);
    }
    // Actually remove events
    for (const auto& e : toRemove) {
        _calendar.removeEvent(e);
        _removedEvents.push_back(e);
    }
    _removed = true;
    std::cout << "Removed " << toRemove.size() << " event(s)" << ".";
    std::cout << std::endl;
}

void RemoveCommand::undo() {
    if (!_removed) return;
    for (const auto& e : _removedEvents) {
        _calendar.addEvent(std::make_unique<Event>(e));
    }
    _removed = false;
    std::cout << "Undo: Restored " << _removedEvents.size() << " event(s).\n";
}

void RemoveCommand::redo() {
    if (_removed) return;
    for (const auto& e : _removedEvents) {
        _calendar.removeEvent(e);
    }
    _removed = true;
    std::cout << "Redo: Removed " << _removedEvents.size() << " event(s).\n";
}

std::vector<char> RemoveCommand::serialize() const {
    std::vector<char> data;
    
    // Serialize command type and size
    std::string commandType = getName();
    size_t commandTypeSize = commandType.size();
    data.resize(sizeof(size_t));
    std::memcpy(data.data(), &commandTypeSize, sizeof(size_t));
    data.insert(data.end(), commandType.begin(), commandType.end());

    // Serialize the boolean _removed
    data.push_back(_removed ? 1 : 0);

    // Serialize the _removedEvents vector
    size_t numEvents = _removedEvents.size();
    size_t currentSize = data.size();
    data.resize(currentSize + sizeof(size_t));
    std::memcpy(data.data() + currentSize, &numEvents, sizeof(size_t));
    
    // Serialize each event
    for (const auto& event : _removedEvents) {
        auto eventData = event.toBinary();
        data.insert(data.end(), eventData.begin(), eventData.end());
    }

    return data;
}

void RemoveCommand::deserialize(const std::vector<char>& data, size_t offset) {
    // Deserialize the boolean _removed
    _removed = data[offset] == 1;
    offset += 1;

    // Deserialize the _removedEvents vector
    size_t numEvents;
    std::memcpy(&numEvents, data.data() + offset, sizeof(size_t));
    offset += sizeof(size_t);
    
    _removedEvents.clear();
    for (size_t i = 0; i < numEvents; ++i) {
        // Use fixed size based on Event structure
        auto eventData = std::vector<char>(data.begin() + offset, 
                                          data.begin() + offset + sizeof(Event));
        _removedEvents.push_back(Event::fromBinary(eventData));
        offset += sizeof(Event);
    }
}