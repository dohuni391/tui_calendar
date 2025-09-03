#ifndef CALENDAR_H
#define CALENDAR_H

#include "Event.hpp"
#include "Date.hpp"
#include "User.hpp"
#include <vector>
#include <memory>
#include <string>
#include <functional>

/**
 * @class Calendar
 * @brief Manages events and user settings for a personal calendar system.
 * 
 * The Calendar class handles storing, retrieving, and managing events for a specific user.
 * It supports time zone handling, event filtering, and various import/export options.
 */
class Calendar {
private:
    /** @brief The user associated with this calendar */
    User _user;
    
    /** @brief Collection of all events in the calendar */
    std::vector<std::unique_ptr<Event>> _events;
    
    /** @brief Time zone offset in hours from UTC */
    int _timezoneOffset;
    
    /** @brief Base directory path for storing calendar data files */
    static const std::string CALENDAR_DIR;
    
    /**
     * @brief Ensures that the calendar storage directory exists
     * @throws std::runtime_error If unable to create the directory
     */
    void ensureDirectoryExists() const;

public:
    /**
     * @brief Default constructor that initializes an empty calendar
     */
    Calendar();
    
    /**
     * @brief Constructs a calendar for a specific user
     * @param user The user to associate with this calendar
     */
    Calendar(const User& user);
    
    /**
     * @brief Generates the filename for user-specific calendar data
     * @param username The username to create the filename for
     * @return String containing the full path to the user's calendar file
     */
    std::string getUserFilename(const std::string& username) const;

    /**
     * @brief Gets the current user of the calendar
     * @return The current user object
     */
    User getUser() const { return _user; }
    
    /**
     * @brief Gets the current timezone offset
     * @return The timezone offset in hours from UTC
     */
    int getTimezoneOffset() const { return _timezoneOffset; }
    
    /**
     * @brief Gets all events in the calendar
     * @return Const reference to the collection of events
     */
    const std::vector<std::unique_ptr<Event>>& getEvents() const { return _events; }
    
    /**
     * @brief Sets the timezone offset
     * @param offset The new timezone offset in hours from UTC
     */
    void setTimezoneOffset(int offset);
    
    /**
     * @brief Changes the user associated with the calendar
     * @param user The new user to associate with the calendar
     */
    void setUser(const User& user);

    /**
     * @brief Adds a new event to the calendar
     * @param event Unique pointer to the event to be added
     */
    void addEvent(std::unique_ptr<Event> event);
    
    /**
     * @brief Removes an event from the calendar by matching its content
     * @param event The event to remove
     */
    void removeEvent(const Event& event);
    
    /**
     * @brief Removes an event from the calendar by its index
     * @param index Index of the event to remove
     * @throws std::out_of_range If the index is invalid
     */
    void removeEvent(int index);
    
    /**
     * @brief Removes all events from the calendar
     */
    void clearEvents() { _events.clear(); }
    
    /**
     * @brief Checks if a specific event exists in the calendar
     * @param event The event to check for
     * @return True if the event exists, false otherwise
     */
    bool isEventExists(const Event& event) const;
    
    /**
     * @brief Checks if an event overlaps with any existing events
     * @param event The event to check for overlaps
     * @return True if there is an overlap, false otherwise
     */
    bool isEventOverlapping(const Event& event) const;
    
    /**
     * @brief Gets events that satisfy a given condition
     * @param predicate Function that defines the filter condition
     * @return Vector of events that match the predicate
     */
    std::vector<Event> getEvents(std::function<bool(const Event&)> predicate) const;
    
    /**
     * @brief Gets events including instances of recurring events that satisfy a condition
     * @param predicate Function that defines the filter condition
     * @return Vector of events that match the predicate, including recurring instances
     */
    std::vector<Event> getEventsIncludingRecurring(std::function<bool(const Event&)> predicate) const;
    
    /**
     * @brief Imports events from an iCalendar format file
     * @param filename Path to the iCal file to import
     * @throws std::runtime_error If the file cannot be read or has an invalid format
     */
    void importFromICalFile(const std::string& filename);
    
    /**
     * @brief Exports calendar events to an iCalendar format file
     * @param filename Path where the iCal file should be saved
     * @throws std::runtime_error If the file cannot be written
     */
    void exportToICalFile(const std::string& filename) const;
    
    /**
     * @brief Saves the calendar to a binary file
     * @throws std::runtime_error If the file cannot be written
     */
    void saveToBinaryFile() const;
    
    /**
     * @brief Loads events from a binary file
     * @param filename Path to the binary file to load
     * @return Vector of events loaded from the file
     * @throws std::runtime_error If the file cannot be read or has an invalid format
     */
    static std::vector<Event> loadFromBinaryFile(const std::string& filename);

    /**
     * @brief Loads all events from the user's calendar file, filtered by predicate
     * @param predicate Function that defines which events to load
     */
    void loadAllCalendarEvents(std::function<bool(const Event&)> predicate);
};

#endif // CALENDAR_H
