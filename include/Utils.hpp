#ifndef UTILS_HPP
#define UTILS_HPP

#include "calendar/Date.hpp"
#include <string>

namespace utils {

    int parseInt(const std::string& str);
    bool parseBool(const std::string& str);
    std::pair<Date, Date> parseDateRange(const std::string& dateStr, bool& hasTime);
    bool isInViewRange(const Date& startBound, const Date& endBound, const Date& startDate, const Date& endDate, bool isAllDay);

} // namespace utils

#endif // UTILS_HPP