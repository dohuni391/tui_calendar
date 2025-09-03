#include "commands/EditCommand.hpp"
#include "calendar/Calendar.hpp"
#include "Utils.hpp"
#include "security/Permission.hpp"
#include <iostream>
#include <algorithm>

EditCommand::EditCommand(Calendar& calendar) : _calendar(calendar) {
    _canUndo = true;
    _commandArgs = {
        {"title", "Event title (partial match)", std::string(""), true, 0},
        {"date", "Event date/time", std::string(""), false, -1}
    };
}

void EditCommand::initializeArguments() {
    _title = getArgument<std::string>("title");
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
}

void EditCommand::validateArguments() {
    if (_title.empty()) {
        throw std::invalid_argument("Title is required.");
    }
}

std::vector<Date> EditCommand::getOccurrencesInRange(const Event& event) const {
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

std::vector<Event> EditCommand::getMatchingEvents() const {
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

void EditCommand::execute() {
    // Check user permissions
    if (_calendar.getUser().getRole() == User::Role::GUEST) {
        std::cout << "Permission denied: Guest users cannot edit events." << std::endl;
        return;
    }
    
    initializeArguments();

    auto matches = getMatchingEvents();

    if (matches.empty()) {
        std::cout << "No matching events found.\n";
        return;
    }

    std::cout << "Found " << matches.size() << " matching event(s):\n";
    for (size_t i = 0; i < matches.size(); ++i) {
        std::cout << (i + 1) << ") " << matches[i] << "\n";
    }

    std::cout << "Select event to edit [1-" << matches.size() << "]: ";
    std::string input;
    std::getline(std::cin, input);
    int choice = utils::parseInt(input);
    if (choice < 1 || choice > (int)matches.size()) {
        std::cout << "Invalid selection.\n";
        return;
    }

    _originalEvent = matches[choice - 1];
    _editedEvent = _originalEvent;

    while (true) {
        std::cout << "\nWhat would you like to edit?\n";
        std::cout << "1) Title\n2) Description\n3) Date range\n4) Priority\n5) Recurrence rule\nChoice [1-6]/quit: ";
        std::getline(std::cin, input);

        if (input == "1") {
            std::cout << "New title [" << _editedEvent.getTitle() << "]: ";
            std::getline(std::cin, input);
            if (!input.empty()) _editedEvent.setTitle(input);
        } else if (input == "2") {
            std::cout << "New description [" << _editedEvent.getDescription() << "]: ";
            std::getline(std::cin, input);
            if (!input.empty()) _editedEvent.setDescription(input);
        } else if (input == "3") {
            std::cout << "New date range (YYYY-MM-DD HH:MM - YYYY-MM-DD HH:MM): ";
            std::getline(std::cin, input);
            if (!input.empty()) {
                bool hasTime = false;
                auto range = utils::parseDateRange(input, hasTime);
                _editedEvent.setStartDate(range.first);
                _editedEvent.setEndDate(range.second);
                _editedEvent.setIsAllDay(!hasTime);
            }
        } else if (input == "4") {
            std::cout << "New priority (0-9) [" << _editedEvent.getPriority() << "]: ";
            std::getline(std::cin, input);
            if (!input.empty()) _editedEvent.setPriority(utils::parseInt(input));
        } else if (input == "5") {
            std::cout << "New recurrence rule (iCalendar format or 'none')\n";
            std::cout << "[current: " << _editedEvent.getRecurrenceRule().toIcalendarString() << "]: ";
            std::getline(std::cin, input);
            if (!input.empty()) {
                if (input == "none") {
                    _editedEvent.setRecurrenceRule(RecurrenceRule());
                } else {
                    try {
                        _editedEvent.setRecurrenceRule(RecurrenceRule::fromIcalendarString(input));
                    } catch (const std::exception& ex) {
                        std::cout << "Invalid recurrence rule: " << ex.what() << "\n";
                    }
                }
            }
        } else {
            break;
        }
    }
    _calendar.removeEvent(_originalEvent);
    _calendar.addEvent(std::make_unique<Event>(_editedEvent));
    std::cout << "Event updated.\n";
    _edited = true;
}

void EditCommand::undo() {
    if (!_edited) { return; }
    _calendar.removeEvent(_editedEvent);
    _calendar.addEvent(std::make_unique<Event>(_originalEvent));
    _edited = false;
    std::cout << "Edit undone.\n";
}

void EditCommand::redo() {
    if (_edited) { return; }
    _calendar.removeEvent(_originalEvent);
    _calendar.addEvent(std::make_unique<Event>(_editedEvent));
    std::cout << "Edit redone.\n";
}

std::vector<char> EditCommand::serialize() const {
    std::vector<char> data;

    // Serialize the command type and size
    std::string commandType = getName();
    size_t commandTypeSize = commandType.size();
    data.resize(sizeof(size_t));
    std::memcpy(data.data(), &commandTypeSize, sizeof(size_t));
    data.insert(data.end(), commandType.begin(), commandType.end());

    // Serialize the boolean _edited
    data.push_back(_edited ? 1 : 0);

    // Serialize the original event
    auto originalData = _originalEvent.toBinary();
    data.insert(data.end(), originalData.begin(), originalData.end());

    // Serialize the edited event
    auto editedData = _editedEvent.toBinary();
    data.insert(data.end(), editedData.begin(), editedData.end());

    return data;
}

void EditCommand::deserialize(const std::vector<char>& data, size_t offset) {
    // Deserialize the boolean _edited
    _edited = data[offset] == 1;
    offset += 1;

    // Deserialize the original event
    auto originalData = std::vector<char>(data.begin() + offset, data.begin() + offset + sizeof(Event));
    _originalEvent = Event::fromBinary(originalData);
    offset += sizeof(Event);

    // Deserialize the edited event
    auto editedData = std::vector<char>(data.begin() + offset, data.begin() + offset + sizeof(Event));
    _editedEvent = Event::fromBinary(editedData);
}
