#ifndef RECURRANCERULE_HPP
#define RECURRANCERULE_HPP

#include "Date.hpp"
#include <string>
#include <array>
#include <set>

class RecurrenceRule {
public:
    typedef std::pair<int, int> DayOfWeek; // <indexOfWeek, dayOfWeek>

    enum class By {
        DATE,
        DAY
    };

    enum class Frequency {
        NONE,
        DAILY,
        WEEKLY,
        MONTHLY,
        YEARLY
    };

    enum class Ends {
        NEVER,
        COUNT,
        UNTIL
    };

private:
    int _interval;
    Frequency _frequency;
    Ends _ends;
    int _count;
    Date _endDate;
    
    By _by; // only for MONTHLY and YEARLY frequency
    std::set<int> _daysOfMonth; // only for MONTHLY and YEARLY frequency
    std::set<DayOfWeek> _daysOfWeek; // <indexOfWeek, dayOfWeek> only for MONTHLY and YEARLY frequency
    
    int _month; // only for YEARLY frequency

public:
    static const int MAX_COUNT; // Maximum count for occurrences
    static const Date MAX_DATE; // Maximum date for occurrences

public:
    RecurrenceRule(
        int interval = 1,
        Frequency frequency = Frequency::NONE,
        int month = 0,
        By by = By::DATE,
        std::set<int> daysOfMonth = {},
        std::set<DayOfWeek> daysOfWeek = {},
        Ends ends = Ends::NEVER,
        int count = 1,
        Date endDate = Date()
    );

    RecurrenceRule(int interval, Frequency frequency, Ends ends, int count = 1, Date endDate = Date());
    RecurrenceRule(int interval, Frequency frequency, std::array<bool, 7> daysOfWeek, Ends ends, int count = 1, Date endDate = Date());
    RecurrenceRule(int interval, Frequency frequency, By by = By::DATE, std::set<int> daysOfMonth = {}, std::set<DayOfWeek> daysOfWeek = {}, Ends ends = Ends::NEVER, int count = 1, Date endDate = Date());
    
    int getInterval() const { return _interval; }
    Frequency getFrequency() const { return _frequency; }
    Ends getEnds() const { return _ends; }
    int getCount() const { return _count; }
    const Date& getEndDate() const { return _endDate; }
    By getBY() const { return _by; }
    const std::set<int>& getDaysOfMonth() const { return _daysOfMonth; }
    const std::set<DayOfWeek>& getDaysOfWeek() const { return _daysOfWeek; }
    int getMonth() const { return _month; }

    // Get the days of the week as a boolean array
    // where true indicates the day is selected (0 = Sunday, 1 = Monday, ..., 6 = Saturday)
    const std::array<bool, 7> getDaysOfWeekArray() const;

    void setInterval(int interval);
    void setFrequency(Frequency frequency);
    void setEnds(Ends ends);
    void setCount(int count);
    void setEndDate(const Date& endDate);
    void setBY(By by);

    void setDaysOfMonth(const std::set<int>& daysOfMonth);
    void addDaysOfMonth(int dayOfMonth);
    void removeDaysOfMonth(int dayOfMonth);

    void setDaysOfWeek(const std::set<DayOfWeek>& daysOfWeek);
    void addDaysOfWeek(const DayOfWeek& dayOfWeek);
    void removeDaysOfWeek(const DayOfWeek& dayOfWeek);

    void setMonth(int month);

    // Icalendar string parsing
    const std::string toIcalendarString() const;
    static RecurrenceRule fromIcalendarString(const std::string& rruleString);

    // Binary serialization
    std::vector<char> toBinary() const;
    static RecurrenceRule fromBinary(const std::vector<char>& data);

    bool operator==(const RecurrenceRule& other) const;

    // Stream output (for debugging)
    friend std::ostream& operator<<(std::ostream& os, const RecurrenceRule& rule);
};

#endif // RECURRANCERULE_HPP