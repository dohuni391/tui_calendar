#include "calendar/Calendar.hpp"
#include "security/Encryption.hpp"
#include "security/Permission.hpp"
#include <iostream>
#include <fstream>
#include <algorithm>
#include <filesystem>

// Define the static constant for the calendar directory
const std::string Calendar::CALENDAR_DIR = "calendar_data";

Calendar::Calendar() : _user("guest", User::Role::GUEST), _timezoneOffset(0) {
    // Load public events as guest
    saveToBinaryFile();
    loadAllCalendarEvents([](const Event& event) {
        return event.isPublic();
    });
}

Calendar::Calendar(const User& user) : _user(user), _timezoneOffset(0) {
    loadAllCalendarEvents([&](const Event& event) {
        if (user.getRole() == User::Role::ADMIN) {
            return true; // Admin can see all events
        } else if (user.getRole() == User::Role::USER) {
            return event.getOwnerUsername() == user.getUsername() || event.isPublic(); // User can see their own events
        } 
        return event.isPublic();
    });
}

void Calendar::setUser(const User& user) {
    // Clear current events
    saveToBinaryFile();
    clearEvents();
    loadAllCalendarEvents([&](const Event& event) {
        if (user.getRole() == User::Role::ADMIN) {
            return true; // Admin can see all events
        } else if (user.getRole() == User::Role::USER) {
            return event.getOwnerUsername() == user.getUsername() || event.isPublic(); // User can see their own events
        } 
        return event.isPublic();
    });
    _user = user;
}

std::vector<Event> Calendar::getEvents(std::function<bool(const Event&)> predicate) const {
    std::vector<Event> filteredEvents; // Change to store Event instead of unique_ptr<Event>
    for (const auto& event : _events) {
        if (event && predicate(*event)) {
            filteredEvents.push_back(*event); // Copy the event directly
        }
    }
    return filteredEvents;
}

std::vector<Event> Calendar::getEventsIncludingRecurring(std::function<bool(const Event&)> predicate) const {
    std::vector<Event> result;
    auto filteredBaseEvent = getEvents(predicate);
    
    for (const auto& event : filteredBaseEvent) {
        if (event.getRecurrenceRule().getFrequency() == RecurrenceRule::Frequency::NONE) {
            result.push_back(event);
        } else {
            // Get all recurrence dates
            std::vector<Date> allOccurrences = event.getRecurrenceDates();
            
            // Create copy events with recurrence dates
            for (const auto& date : allOccurrences) {
                Event occurrence(event);
                occurrence.setStartDate(date);
                occurrence.setEndDate(date + event.getDuration());
                result.push_back(occurrence);
            }
        }
    }

    return result;
}

void Calendar::addEvent(std::unique_ptr<Event> event) {
    if (!event) return;
    event->convertTimezone(_timezoneOffset);
    if (_user.getRole() == User::Role::ADMIN) {
        // Admins may add events on behalf of other users: write the event into its owner's file.
        User temp = _user;
        User eventOwner(event->getOwnerUsername(), User::Role::USER); // Create a temp user
        setUser(eventOwner);
        _events.push_back(std::move(event));
        saveToBinaryFile();
        setUser(temp); // Restore original user (reloads all events, including the new one)
        return;
    }
    _events.push_back(std::move(event));
}
void Calendar::removeEvent(const Event& event) {
    if (_user.getRole() == User::Role::ADMIN) {
        User temp = _user;
        User eventOwner(event.getOwnerUsername(), User::Role::USER); // Create a temp user
        setUser(eventOwner);
        auto it = std::remove_if(_events.begin(), _events.end(),
            [&event](const std::unique_ptr<Event>& e) { return *e == event; });
        _events.erase(it, _events.end());
        saveToBinaryFile();
        setUser(temp); // Restore original user
        return;
    }

    auto it = std::remove_if(_events.begin(), _events.end(),
        [&event](const std::unique_ptr<Event>& e) { return *e == event; });
    _events.erase(it, _events.end());
}
void Calendar::removeEvent(int index) {
    if (index >= 0 && static_cast<size_t>(index) < _events.size()) _events.erase(_events.begin() + index);
}

bool Calendar::isEventExists(const Event& event) const {
    for (const auto& e : _events) {
        if (e && *e == event) return true;
    }
    return false;
}
bool Calendar::isEventOverlapping(const Event& event) const {
    for (const auto& e_ptr : _events) {
        if (!e_ptr) { // Check if the unique_ptr is valid
            continue;
        }
        if (event.isOverlapping(*e_ptr)) {
            return true;
        }
    }
    return false; // No overlap found with any existing event
}

void Calendar::setTimezoneOffset(int offset) {
    _timezoneOffset = offset;
    for (auto& event : _events) {
        if (event) {
            event->convertTimezone(offset);
        }
    }
}

// import and export the calendar to a file in iCalendar format
void Calendar::exportToICalFile(const std::string& filename) const {
    std::ofstream outfile(filename);
    if (!outfile.is_open()) {
        throw std::runtime_error("Error creating file: " + filename);
    }

    outfile << "BEGIN:VCALENDAR\n";
    outfile << "VERSION:2.0\n";
    outfile << "PRODID:DOHUNI391@GMAIL.COM\n"; // You can customize this

    for (const auto& event : _events) {
        if (event) {
            outfile << event->toIcalendarString();
        }
    }

    outfile << "END:VCALENDAR\n";
    outfile.close();
}
void Calendar::importFromICalFile(const std::string& filename) {
    std::ifstream infile(filename);
    if (!infile.is_open()) {
        // Handle error: file could not be opened
        throw std::runtime_error("Could not open file for reading");
    }

    std::string line;
    while (std::getline(infile, line)) {
        // Parse the line and create Event objects as needed
        // This is a simplified example; you would need to handle the iCalendar format properly
        if (line.find("BEGIN:VEVENT") != std::string::npos) {
            std::string eventString = line + "\n";
            while (std::getline(infile, line)) {
                eventString += line + "\n";
                if (line.find("END:VEVENT") != std::string::npos) {
                    break;
                }
            }
            Event event = Event::fromIcalendarString(eventString);
            event.setOwnerUsername(_user.getUsername());
            _events.push_back(std::move(std::make_unique<Event>(event)));
        }
    }

    infile.close();
}

// Save and load the calendar to a binary file
void Calendar::saveToBinaryFile() const {
    // Ensure directory exists before trying to save
    ensureDirectoryExists();

    std::string filename = getUserFilename(getUser().getUsername());
    
    std::ofstream outfile(filename, std::ios::binary);
    if (!outfile.is_open()) {
        throw std::runtime_error("Could not open file for writing: " + filename);
    }

    // Serialize user
    std::string username = _user.getUsername();
    size_t usernameSize = username.size();
    outfile.write(reinterpret_cast<const char*>(&usernameSize), sizeof(size_t));
    outfile.write(username.c_str(), usernameSize);
    
    // Serialize user role
    User::Role role = _user.getRole();
    outfile.write(reinterpret_cast<const char*>(&role), sizeof(User::Role));

    // Serialize user's events
    std::vector<Event> events = getEvents([&](const Event& event) { return event.getOwnerUsername() == username; });
    size_t numEvents = events.size();
    outfile.write(reinterpret_cast<const char*>(&numEvents), sizeof(size_t));
    for (const auto& event : events) {
        std::vector<char> eventBinary = event.toBinary();
        size_t eventBinarySize = eventBinary.size();
        outfile.write(reinterpret_cast<const char*>(&eventBinarySize), sizeof(size_t));
        outfile.write(eventBinary.data(), eventBinarySize);
    }
    outfile.close();
}
std::vector<Event> Calendar::loadFromBinaryFile(const std::string& filename) {
    std::vector<Event> events;
    std::ifstream infile(filename, std::ios::binary);
    if (!infile.is_open()) {
        throw std::runtime_error("Could not open file for reading: " + filename);
    }

    infile.seekg(0, std::ios::end);
    const size_t fileSize = static_cast<size_t>(infile.tellg());
    infile.seekg(0, std::ios::beg);

    auto readSize = [&]() {
        size_t value = 0;
        if (!infile.read(reinterpret_cast<char*>(&value), sizeof(size_t)) || value > fileSize) {
            throw std::runtime_error("Corrupt calendar file: " + filename);
        }
        return value;
    };

    // Deserialize user
    size_t usernameSize = readSize();
    std::string username(usernameSize, ' ');
    infile.read(&username[0], usernameSize);
    
    // Deserialize user role
    User::Role role;
    infile.read(reinterpret_cast<char*>(&role), sizeof(User::Role));

    // Deserialize events
    size_t numEvents = readSize();
    for (size_t i = 0; i < numEvents; ++i) {
        size_t eventBinarySize = readSize();
        std::vector<char> eventBinary(eventBinarySize);
        if (!infile.read(eventBinary.data(), eventBinarySize)) {
            throw std::runtime_error("Corrupt calendar file: " + filename);
        }
        events.push_back(Event::fromBinary(eventBinary));
    }
    infile.close();
    return events;
}

// Helper method to get the filename for a user
std::string Calendar::getUserFilename(const std::string& username) const {
    // Create a hashed filename based on username
    std::string hashedName = Encryption::hashString(username);
    return CALENDAR_DIR + "/" + "calendar_" + hashedName + ".bin";
}

// Helper method to ensure the calendar data directory exists
void Calendar::ensureDirectoryExists() const {
    std::error_code ec;
    if (!std::filesystem::exists(CALENDAR_DIR, ec)) {
        if (ec) {
            std::cerr << "Error checking if calendar directory exists: " << ec.message() << std::endl;
            return;
        }
        
        // Try to create the directory
        if (!std::filesystem::create_directory(CALENDAR_DIR, ec)) {
            std::cerr << "Error creating calendar directory: " << ec.message() << std::endl;
        }
    }
}

// Load events that matches predicate from all users
void Calendar::loadAllCalendarEvents(std::function<bool(const Event&)> predicate) {
    try {
        // Ensure the calendar directory exists
        ensureDirectoryExists();
        
        for (const auto& entry : std::filesystem::directory_iterator(CALENDAR_DIR)) {
            if (!entry.is_regular_file() || entry.path().extension() != ".bin" || entry.path().filename().string().find("calendar_") != 0) {
                continue; // Skip if not a regular file or not a .bin file
            }

            try {
                for (const auto& event : loadFromBinaryFile(entry.path().string())) {
                    if (predicate(event)) {
                        auto loaded = std::make_unique<Event>(event);
                        loaded->convertTimezone(_timezoneOffset);
                        _events.push_back(std::move(loaded));
                    }
                }
            } catch (const std::exception& e) {
                // Skip this file if there's an error reading it
                std::cerr << "Error reading calendar file " << entry.path().string() << ": " << e.what() << std::endl;
            }
        }
    } catch (const std::filesystem::filesystem_error& e) {
        std::cerr << "Filesystem error: " << e.what() << std::endl;
    }
}