#include "calendar/Date.hpp"
#include "Utils.hpp"

#include <iomanip>
#include <sstream>
#include <regex>
#include <stdexcept>
#include <ctime>
#include <algorithm>

#include <iostream>

Date::Date() : _minute(0), _hour(0), _day(1), _month(1), _year(2000), _timezoneOffset(0) {}
Date::Date(int minute, int hour, int day, int month, int year, int timezoneOffset)
: _minute(minute), _hour(hour), _day(day), _month(month), _year(year), _timezoneOffset(timezoneOffset) {
    if (minute < 0 || minute > 59) {
        throw std::invalid_argument("Invalid minute provided: " + std::to_string(minute));
    }
    if (hour < 0 || hour > 23) {
        throw std::invalid_argument("Invalid hour provided: " + std::to_string(hour));
    }
    if (day < 1 || day > GetDaysInMonth(month, year)) {
        throw std::invalid_argument("Invalid day provided: " + std::to_string(day));
    }
    if (month < 1 || month > 12) {
        throw std::invalid_argument("Invalid month provided: " + std::to_string(month));
    }
    if (year < 2000) {
        throw std::invalid_argument("Invalid year provided: " + std::to_string(year));
    }
}
Date::Date(int day, int month, int year) : Date(0, 0, day, month, year, 0) {}

int Date::getDayOfWeek() const {
    return GetDayOfWeek(_day, _month, _year);
}
int Date::getDayOfWeekIndexInMonth() const {
    int firstDayOfMonth = GetDayOfWeek(1, _month, _year);
    return (firstDayOfMonth + _day - 1) % 7; // Adjusting for the first day of the month
}
int Date::getDaysInMonth() const {
    return GetDaysInMonth(_month, _year);
}

bool Date::isSameDay(const Date& other) const {
    return _day == other._day && _month == other._month && _year == other._year;
}

void Date::setMinute(int minute) {
    if (minute < 0 || minute > 59) {
        throw std::invalid_argument("Invalid minute provided.");
    }
    _minute = minute;
}
void Date::setHour(int hour) {
    if (hour < 0 || hour > 23) {
        throw std::invalid_argument("Invalid hour provided.");
    }
    _hour = hour;
}
void Date::setDay(int day) {
    if (day < 1 || day > GetDaysInMonth(_month, _year)) {
        throw std::invalid_argument("Invalid day provided.");
    }
    _day = day;
}
void Date::setMonth(int month) {
    if (month < 1 || month > 12) {
        throw std::invalid_argument("Invalid month provided: " + std::to_string(month));
    }

    if (_day > GetDaysInMonth(month, _year)) {
        _day = GetDaysInMonth(month, _year);
    }
    _month = month;
}
void Date::setYear(int year) {
    if (year < 2000) {
        throw std::invalid_argument("Invalid year provided: " + std::to_string(year));
    }

    if (_day > GetDaysInMonth(_month, year)) {
        _day = GetDaysInMonth(_month, year);
    }
    _year = year;
}
void Date::setTimezoneOffset(int offset) {
    _timezoneOffset = offset;
    addHours(offset);
}

void Date::addMinutes(int minutes) {
    if (minutes < 0) {
        for (int i = 0; i < -minutes; ++i) {
            if (_minute == 0) {
                addHours(-1);
                setMinute(59);
            } else {
                setMinute(_minute - 1);
            }
        }
    } else {
        for (int i = 0; i < minutes; ++i) {
            if (_minute == 59) {
                addHours(1);
                setMinute(0);
            } else {
                setMinute(_minute + 1);
            }
        }
    }
}
void Date::addHours(int hours) {
    if (hours < 0) {
        for (int i = 0; i < -hours; ++i) {
            if (_hour == 0) {
                addDays(-1);
                setHour(23);
            } else {
                setHour(_hour - 1);
            }
        }
    } else {
        for (int i = 0; i < hours; ++i) {
            if (_hour == 23) {
                addDays(1);
                setHour(0);
            } else {
                setHour(_hour + 1);
            }
        }
    }
}
void Date::addDays(int days) {
    if (days < 0) {
        for (int i = 0; i < -days; ++i) {
            if (_day == 1) {
                addMonths(-1);
                setDay(GetDaysInMonth(_month, _year));
            } else {
                setDay(_day - 1);
            }
        }
    } else {
        for (int i = 0; i < days; ++i) {
            if (_day == GetDaysInMonth(_month, _year)) {
                addMonths(1);
                setDay(1);
            } else {
                setDay(_day + 1);
            }
        }
    }
}
void Date::addMonths(int months) {
    if (months < 0) {
        for (int i = 0; i < -months; ++i) {
            if (_month == 1) {
                addYears(-1);
                setMonth(12);
            } else {
                setMonth(_month - 1);
            }
        }
    } else {
        for (int i = 0; i < months; ++i) {
            if (_month == 12) {
                setMonth(1);
                addYears(1);
            } else {
                setMonth(_month + 1);
            }
        }
    }
}
void Date::addYears(int years) {
    setYear(_year + years);
}

bool Date::_IsLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}
int Date::_CountLeapYears(int year) {
    return year / 4 - year / 100 + year / 400;
}
int Date::_GetTotalDays(int day, int month, int year) {
    int totalDays = (year - 1) * 365 + _CountLeapYears(year - 1);
    for (int i = 1; i < month; i++) {
        totalDays += GetDaysInMonth(i, year);
    }
    return totalDays + day;
}
int Date::GetDaysInMonth(int month, int year) {
    if (month < 1 || month > 12 || year < 2000) {
        throw std::invalid_argument("Invalid date provided:" + std::to_string(month) + ", " + std::to_string(year));
    }
    if (month == 2) {
        return _IsLeapYear(year) ? 29 : 28;
    }
    return (month == 4 || month == 6 || month == 9 || month == 11) ? 30 : 31;
}
int Date::GetDayOfWeek(int day, int month, int year) {
    if (day < 1 || day > GetDaysInMonth(month, year) || month < 1 || month > 12 || year < 2000) {
        throw std::invalid_argument("Invalid date provided: " + std::to_string(day) + ", " + std::to_string(month) + ", " + std::to_string(year));
    }
    return _GetTotalDays(day, month, year) % 7; // 0 = Sunday, 1 = Monday, ..., 6 = Saturday
}

std::string Date::GetDayOfWeekName(int dayOfWeek) {
    static const std::string dayNames[] = {"SU", "MO", "TU", "WE", "TH", "FR", "SA"};
    return dayNames[dayOfWeek];
}
std::string Date::GetMonthName(int month) {
    static const std::string monthNames[] = {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"};
    return monthNames[month - 1];
}

int Date::GetMinutesBetween(const Date& start, const Date& end) {
    long long totalDaysSinceEpochStart = start._GetTotalDays(start._day, start._month, start._year) - 1;
    long long totalMinutesStart = totalDaysSinceEpochStart * 1440LL + start._hour * 60LL + start._minute;

    long long totalDaysSinceEpochEnd = end._GetTotalDays(end._day, end._month, end._year) - 1;
    long long totalMinutesEnd = totalDaysSinceEpochEnd * 1440LL + end._hour * 60LL + end._minute;

    long long diffMinutes = totalMinutesEnd - totalMinutesStart;

    int duration = (diffMinutes > INT_MAX) ? INT_MAX : (diffMinutes < INT_MIN) ? INT_MIN : static_cast<int>(diffMinutes);
    return duration;
}

Date Date::GetToday() {
    time_t t = time(0);
    tm* now = localtime(&t);

    return Date(0, 0, now->tm_mday, now->tm_mon + 1, now->tm_year + 1900);
}
Date Date::GetNow() {
    time_t t = time(0);
    tm* now = localtime(&t);

    return Date(now->tm_min, now->tm_hour, now->tm_mday, now->tm_mon + 1, now->tm_year + 1900);
}

std::string Date::toString(const std::string& format) const {
    std::ostringstream oss;
    bool date = false;
    bool time = false;
    if (format == "YYYY-MM-DD HH:MM") {
        date = true;
        time = true;
    } else if (format == "YYYY-MM-DD") {
        date = true;
    } else if (format == "HH:MM") {
        time = true;
    } else {
        throw std::invalid_argument("Invalid format string provided.");
    }

    if (date) {
        oss << std::setfill('0')
            << std::setw(4) << _year
            << "-" << std::setw(2) << _month
            << "-" << std::setw(2) << _day << " ";
    }

    if (time) {
        oss << std::setfill('0')
            << std::setw(2) << _hour
            << ":" << std::setw(2) << _minute;
    }

    return oss.str();
}
Date Date::fromString(const std::string& dateString, bool& hasTime) {
    std::regex dateRegex("^(\\d{4})-(\\d{2})-(\\d{2})$");
    std::regex datetimeRegex("^(\\d{4})-(\\d{2})-(\\d{2}) (\\d{2}):(\\d{2})$");
    std::regex timeRegex("^(\\d{2}):(\\d{2})$");
    std::smatch match;

    int year = 0, month = 0, day = 0, hour = 0, minute = 0;
    hasTime = false;

    if (std::regex_match(dateString, match, datetimeRegex)) {
        if (match.size() == 6) {
            hasTime = true;
            try {
                year = utils::parseInt(match[1].str());
                month = utils::parseInt(match[2].str());
                day = utils::parseInt(match[3].str());
                hour = utils::parseInt(match[4].str());
                minute = utils::parseInt(match[5].str());
            } catch (const std::out_of_range& oor) {
                throw std::invalid_argument("Error: Date/time component out of range in '" + dateString + "'.");
            }
        } else {
            throw std::invalid_argument("Error: Malformed datetime string (regex match issue) '" + dateString + "'.");
        }
    } else if (std::regex_match(dateString, match, dateRegex)) {
        if (match.size() == 4) {
            hasTime = false;
            try {
                year = utils::parseInt(match[1].str());
                month = utils::parseInt(match[2].str());
                day = utils::parseInt(match[3].str());
            } catch (const std::out_of_range& oor) {
                throw std::invalid_argument("Error: Date component out of range in '" + dateString + "'.");
            }
        } else {
            throw std::invalid_argument("Error: Malformed date string (regex match issue) '" + dateString + "'.");
        }
    } else if (std::regex_match(dateString, match, timeRegex)) {
        if (match.size() == 3) {
            hasTime = true;
            try {
                Date today = GetToday();
                year = today.getYear();
                month = today.getMonth();
                day = today.getDay();
                hour = utils::parseInt(match[1].str());
                minute = utils::parseInt(match[2].str());
            } catch (const std::out_of_range& oor) {
                throw std::invalid_argument("Error: Time component out of range in '" + dateString + "'.");
            }
        } else {
            throw std::invalid_argument("Error: Malformed time string (regex match issue) '" + dateString + "'.");
        }
    } else {
        throw std::invalid_argument("Error: Date string '" + dateString + "' is not in YYYY-MM-DD or YYYY-MM-DD HH:MM format.");
    }

    // The Date constructor performs thorough validation (e.g., day for month, leap year)
    try {
        return Date(minute, hour, day, month, year);
    } catch (const std::exception& e) {
        // Catch exceptions from Date constructor (e.g. invalid day for month)
        throw std::invalid_argument("Error: Invalid date components in '" + dateString + "': " + e.what());
    }
}

std::string Date::toIcalendarDateString() const {
    std::ostringstream oss;
    oss << std::setfill('0')
        << std::setw(4) << _year
        << std::setw(2) << _month
        << std::setw(2) << _day;
    return oss.str();
}
std::string Date::toIcalendarDateTimeString() const {
    std::ostringstream oss;
    oss << toIcalendarDateString()
        << "T"
        << std::setfill('0')
        << std::setw(2) << _hour
        << std::setw(2) << _minute
        << std::setw(2) << 0;
    return oss.str();
}
Date Date::fromIcalendarString(const std::string& dateString) {
    if (dateString.length() < 8) {
        throw std::invalid_argument("Invalid date string provided.");
    }

    int year = utils::parseInt(dateString.substr(0, 4));
    int month = utils::parseInt(dateString.substr(4, 2));
    int day = utils::parseInt(dateString.substr(6, 2));
    int hour = 0, minute = 0;

    if (dateString.length() > 8) {
        if (dateString[8] != 'T' || dateString.length() < 15) {
            throw std::invalid_argument("Invalid date string format.");
        }
        hour = utils::parseInt(dateString.substr(9, 2));
        minute = utils::parseInt(dateString.substr(11, 2));
    }

    return Date(minute, hour, day, month, year);
}

std::vector<char> Date::toBinary() const {
    std::vector<char> data;
    data.resize(6 * sizeof(int)); // _minute, _hour, _day, _month, _year, _timezoneOffset
    char* ptr = data.data();

    memcpy(ptr, &_minute, sizeof(int));
    ptr += sizeof(int);
    memcpy(ptr, &_hour, sizeof(int));
    ptr += sizeof(int);
    memcpy(ptr, &_day, sizeof(int));
    ptr += sizeof(int);
    memcpy(ptr, &_month, sizeof(int));
    ptr += sizeof(int);
    memcpy(ptr, &_year, sizeof(int));
    ptr += sizeof(int);
    memcpy(ptr, &_timezoneOffset, sizeof(int));

    return data;
}
Date Date::fromBinary(const std::vector<char>& data) {
    if (data.size() < 6 * sizeof(int)) {
        throw std::runtime_error("Insufficient data to reconstruct Date object.");
    }

    const char* ptr = data.data();
    int minute, hour, day, month, year, timezoneOffset;

    memcpy(&minute, ptr, sizeof(int));
    ptr += sizeof(int);
    memcpy(&hour, ptr, sizeof(int));
    ptr += sizeof(int);
    memcpy(&day, ptr, sizeof(int));
    ptr += sizeof(int);
    memcpy(&month, ptr, sizeof(int));
    ptr += sizeof(int);
    memcpy(&year, ptr, sizeof(int));
    ptr += sizeof(int);
    memcpy(&timezoneOffset, ptr, sizeof(int));

    return Date(minute, hour, day, month, year, timezoneOffset);
}

bool Date::operator==(const Date& other) const {
    return _minute == other._minute && _hour == other._hour && _day == other._day && _month == other._month && _year == other._year;
}
bool Date::operator!=(const Date& other) const {
    return !(*this == other);
}
bool Date::operator<(const Date& other) const {
    if (_year != other._year) return _year < other._year;
    if (_month != other._month) return _month < other._month;
    if (_day != other._day) return _day < other._day;
    if (_hour != other._hour) return _hour < other._hour;
    return _minute < other._minute;
}
bool Date::operator<=(const Date& other) const {
    return *this < other || *this == other;
}
bool Date::operator>(const Date& other) const {
    return !(*this <= other);
}
bool Date::operator>=(const Date& other) const {
    return !(*this < other);
}

Date Date::operator+(int minutes) const {
    Date newDate = *this;
    newDate.addMinutes(minutes);
    return newDate;
}
Date Date::operator-(int minutes) const {
    Date newDate = *this;
    newDate.addMinutes(-minutes);
    return newDate;
}

std::ostream& operator<<(std::ostream& os, const Date& date) {
    os << date._day << "/" << date._month << "/" << date._year << " "
       << std::setfill('0') << std::setw(2) << date._hour << ":"
       << std::setfill('0') << std::setw(2) << date._minute;
    return os;
}