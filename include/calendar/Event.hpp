#ifndef EVENT_HPP
#define EVENT_HPP

#include "Date.hpp"
#include "RecurrenceRule.hpp"
#include <string>
#include <vector>
#include <utility>
#include <iostream>

class Event {
private:
    std::string _title;
    std::string _description;
    int _priority;
    bool _isPublic;
    Date _startDate;
    Date _endDate;
    RecurrenceRule _rule;
    
    bool _isAllDay;
    std::string _ownerUsername; // Username of the event owner
    int _timezoneOffset; // Timezone offset in minutes
    int _durationInMinutes; // Duration in minutes for the event

public:
    Event() : _title(""), _description(""), _priority(0), _isPublic(false), _startDate(Date()), _endDate(Date()), _rule(RecurrenceRule()), _isAllDay(false), _ownerUsername("guest"), _timezoneOffset(0), _durationInMinutes(0) {}
    Event(const std::string& title, const std::string& description, Date startDate, Date endDate, int priority = 0, bool isAllDay = false, bool isPublic = false, const RecurrenceRule& rule = RecurrenceRule(), const std::string& ownerUsername = "guest", int timezoneOffset = 0); // Note: startDate and endDate are now by value
    Event(const std::string& title, const Date& date) : Event(title, "", date, date, 0, true, false) {};
    const std::string& getTitle() const { return _title; }
    const std::string& getDescription() const { return _description; }
    int getPriority() const { return _priority; }
    bool isAllDay() const { return _isAllDay; }
    bool isPublic() const { return _isPublic; }
    const Date& getStartDate() const { return _startDate; }
    Date& getStartDate() { return _startDate; } // non-const version
    const Date& getEndDate() const { return _endDate; }
    Date& getEndDate() { return _endDate; } // non-const version
    const RecurrenceRule& getRecurrenceRule() const { return _rule; }
    int getDuration() const { return _durationInMinutes; }
    const std::string& getOwnerUsername() const { return _ownerUsername; }
    
    bool hasDescription() const { return !_description.empty(); }
    bool isRecurring() const { return _rule.getFrequency() != RecurrenceRule::Frequency::NONE; }
    std::vector<Date> getRecurrenceDates() const;
    bool isOverlapping(const Event& other) const;
    
    void setTitle(const std::string& title);
    void setDescription(const std::string& description) { _description = description; }
    void setPriority(int priority);
    void setIsAllDay(bool isAllDay);
    void setIsPublic(bool isPublic) { _isPublic = isPublic; }
    void setStartDate(const Date& startDate);
    void setEndDate(const Date& endDate);
    void setRecurrenceRule(const RecurrenceRule& rule) { _rule = rule; }
    void setOwnerUsername(const std::string& ownerUsername) { _ownerUsername = ownerUsername; }
    // Converts the event to the given timezone offset (all-day events keep their calendar day).
    void convertTimezone(int offset);
    
    // Icalendar string parsing
    const std::string toIcalendarString() const;
    static Event fromIcalendarString(const std::string& icalString);

    // Binary serialization
    std::vector<char> toBinary() const;
    static Event fromBinary(const std::vector<char>& data);

    bool operator==(const Event& other) const;
    bool operator!=(const Event& other) const;
    bool operator<(const Event& other) const;
    bool operator>(const Event& other) const;
    bool operator<=(const Event& other) const;
    bool operator>=(const Event& other) const;

    friend std::ostream& operator<<(std::ostream& os, const Event& event);
};

#endif // EVENT_HPP