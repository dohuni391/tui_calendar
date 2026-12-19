#include "commands/ViewCommand.hpp"
#include "Utils.hpp"
#include "security/Permission.hpp"
#include <iostream>
#include <iomanip>
#include <algorithm>

ViewCommand::ViewCommand(Calendar& calendar) : _calendar(calendar), _showAll(false), _priorityFilter(-1), _isPublicFilter(false), _isPrivateFilter(false), _limit(15), _showPast(false) {
    _commandArgs = {
        {"date", "Show events for a specific or ranged date/time (YYYY-MM-DD HH:MM)", ArgumentValue(std::string("")), false, -1},
        {"all", "Show all events", ArgumentValue(false), false, -1},
        {"priority", "Filter by priority level (0-9)", ArgumentValue(-1), false, -1},
        {"public", "Filter by public events", ArgumentValue(false), false, -1},
        {"private", "Filter by private events", ArgumentValue(false), false, -1},
        {"search", "Filter by search term", ArgumentValue(std::string("")), false, -1},
        {"limit", "Limit number of events shown", ArgumentValue(15), false, -1},
    };
    // format is not supported for now
    // {"format", "Output format (table/list)", ArgumentValue(std::string("table")), false, -1}
}

void ViewCommand::initializeArguments() {
    _showAll = getArgument<bool>("all");

    bool hasTime = false;
    std::string dateStr = getArgument<std::string>("date");
    if (dateStr.empty()) {
        _startDate = Date::GetToday();
        _startDate.assumeTimezoneOffset(_calendar.getTimezoneOffset());
        _endDate = _startDate;
        _endDate.addDays(1); // Default to the next day
    } else {
        // Parse date range
        std::pair<Date, Date> dateRange = utils::parseDateRange(dateStr, hasTime, _calendar.getTimezoneOffset());
        _startDate = dateRange.first;
        _endDate = dateRange.second;
    }

    _priorityFilter = getArgument<int>("priority");
    _isPublicFilter = getArgument<bool>("public");
    _isPrivateFilter = getArgument<bool>("private");
    _searchTerm = getArgument<std::string>("search");
    _limit = getArgument<int>("limit");

    validateArguments();
}
void ViewCommand::validateArguments() {
    if (_startDate > _endDate) {
        throw std::invalid_argument("Invalid date range: start date is after end date");
    }
    
    if (_priorityFilter < -1 || _priorityFilter > 9) {
        throw std::invalid_argument("Priority filter must be between 0 and 9 or -1 for no filter");
    }
    
    if (_limit < -1) {
        throw std::invalid_argument("Limit must be a non-negative integer or -1 for no limit");
    }

    if (_isPublicFilter && _isPrivateFilter) {
        throw std::invalid_argument("Cannot filter by both public and private events");
    }
}

std::vector<Event> ViewCommand::getFilteredEvents() const {
    // First filter base events (without expanding recurring events)
    auto filter = [this](const Event& event) {
        // Apply priority filter
        if (_priorityFilter >= 0 && event.getPriority() != _priorityFilter) {
            return false;
        }
        
        // Apply search term filter
        if (!_searchTerm.empty() && 
            event.getTitle().find(_searchTerm) == std::string::npos && 
            event.getDescription().find(_searchTerm) == std::string::npos) {
            return false;
        }
        
        // Check permissions for private events
        if (!event.isPublic()) {
            User eventOwner(event.getOwnerUsername(), User::Role::USER);
            if (!Permission::canViewPrivateEvent(_calendar.getUser(), eventOwner)) {
                return false;
            }
        }

        // Apply public/private filter
        if (_isPublicFilter && !event.isPublic()) {
            return false;
        }
        if (_isPrivateFilter && event.isPublic()) {
            return false;
        }

        return true;
    };
    
    // Get filtered base events
    std::vector<Event> baseEvents = _calendar.getEvents(filter);
    std::vector<Event> result;
    
    // Process events
    for (const auto& event : baseEvents) {
        if (event.getRecurrenceRule().getFrequency() == RecurrenceRule::Frequency::NONE) {
            // Non-recurring event - check if it's in view range
            if (_showAll || utils::isInViewRange(_startDate, _endDate, event.getStartDate(), event.getEndDate(), event.isAllDay())) {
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

    // Apply limit if specified
    if (_limit > 0 && static_cast<size_t>(_limit) < result.size()) {
        result.resize(_limit);
    }
    
    return result;
}

std::vector<Date> ViewCommand::getOccurrencesInRange(const Event& event) const {
    std::vector<Date> occurrences;

    if (_showAll) {
        // For "all events" view, just show the base event and recurrence pattern
        occurrences.push_back(event.getStartDate());
        return occurrences;
    }
    
    // Get all recurrence dates
    std::vector<Date> allOccurrences = event.getRecurrenceDates();
    
    // Filter to only those in our range
    for (const auto& date : allOccurrences) {
        Date startDate = date;
        Date endDate = date + event.getDuration();
        if (utils::isInViewRange(_startDate, _endDate, startDate, endDate, event.isAllDay())) {
            occurrences.push_back(date);
        }
    }
    
    return occurrences;
}

void ViewCommand::execute() {
    initializeArguments();
    std::vector<Event> events = getFilteredEvents();
    printEvents(events);
}

void ViewCommand::printEvents(const std::vector<Event>& events) const {
    if (events.empty()) {
        std::cout << "No events found matching the criteria." << std::endl;
        return;
    }

    // Might support for different format in the future.

    printList(events);
}

void ViewCommand::printList(const std::vector<Event>& events) const {
    for (const auto& event : events) {
        std::cout << "- " << event << "\n";
    }
    // Apply limit if specified
    if (_limit > 0 && events.size() == static_cast<size_t>(_limit)) {
        std::cout << "Reached the maximum limit of displaying events. (adjust with --limit)" << std::endl;
    }
}