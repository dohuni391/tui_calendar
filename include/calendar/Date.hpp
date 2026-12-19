#ifndef DATE_HPP
#define DATE_HPP

#include <string>
#include <vector>
#include <ostream>

class Date {
private:
    int _minute;
    int _hour;
    int _day;
    int _month;
    int _year;

    int _timezoneOffset;

    static bool _IsLeapYear(int year);
    static int _CountLeapYears(int year);
    static int _GetTotalDays(int day, int month, int year);

public:
    Date();
    Date(int minute, int hour, int day, int month, int year, int timezoneOffset = 0);
    Date(int day, int month, int year);

    int getMinute() const { return _minute; }
    int getHour() const { return _hour; }
    int getDay() const { return _day; }
    int getMonth() const { return _month; }
    int getYear() const { return _year; }
    int getTimezoneOffset() const { return  _timezoneOffset; }

    int getDayOfWeek() const;
    int getDayOfWeekIndexInMonth() const;
    int getDaysInMonth() const;
    bool isSameDay(const Date& other) const;
    
    void setMinute(int minute);
    void setHour(int hour);
    void setDay(int day);
    void setMonth(int month);
    void setYear(int year);
    // Converts this date to the given timezone offset (shifts the clock time by the difference).
    void setTimezoneOffset(int offset);
    // Labels this date as being in the given timezone offset without changing the clock time.
    void assumeTimezoneOffset(int offset) { _timezoneOffset = offset; }
    // Minutes since 0001-01-01 00:00 UTC, used for timezone-independent comparisons.
    long long toUtcMinutes() const;
    
    void addMinutes(int minutes);
    void addHours(int hours);
    void addDays(int days);
    void addMonths(int months);
    void addYears(int years);
    
    // Static methods
    static int GetDaysInMonth(int month, int year);
    static int GetDayOfWeek(int day, int month, int year);
    static std::string GetDayOfWeekName(int dayOfWeek);
    static std::string GetMonthName(int month);

    static int GetMinutesBetween(const Date& start, const Date& end);

    static Date GetToday();
    static Date GetNow();

    // Date string parsing
    std::string toString(const std::string& format) const;
    static Date fromString(const std::string& dateString, bool& hasTime);

    // ICalendar string parsing
    std::string toIcalendarDateString() const;
    std::string toIcalendarDateTimeString() const;
    static Date fromIcalendarString(const std::string& dateString);

    // Binary serialization
    std::vector<char> toBinary() const;
    static Date fromBinary(const std::vector<char>& data);

    // Comparison operators
    bool operator==(const Date& other) const;
    bool operator!=(const Date& other) const;
    bool operator<(const Date& other) const;
    bool operator<=(const Date& other) const;
    bool operator>(const Date& other) const;
    bool operator>=(const Date& other) const;

    Date operator+(int minutes) const;
    Date operator-(int minutes) const;

    // Stream output (for debugging)
    friend std::ostream& operator<<(std::ostream& os, const Date& date);
};

#endif // DATE_HPP