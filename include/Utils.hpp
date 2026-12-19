#ifndef UTILS_HPP
#define UTILS_HPP

#include "calendar/Date.hpp"
#include <string>
#include <utility>

namespace utils {

    int parseInt(const std::string& str);
    bool parseBool(const std::string& str);
    // Parses a date/time range. The resulting dates are wall-clock times in the given timezone offset.
    std::pair<Date, Date> parseDateRange(const std::string& dateStr, bool& hasTime, int timezoneOffset = 0);
    bool isInViewRange(const Date& startBound, const Date& endBound, const Date& startDate, const Date& endDate, bool isAllDay);

} // namespace utils

#endif // UTILS_HPP