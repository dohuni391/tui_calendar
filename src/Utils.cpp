#include "Utils.hpp"
#include "calendar/Date.hpp"
#include <stdexcept>
#include <regex>


namespace utils {
    int parseInt(const std::string& str) {
        std::size_t pos = 0;
        int parsed_value = 0;

        try {
            parsed_value = std::stoi(str, &pos);
        } catch (const std::invalid_argument& ia) {
            // Re-throw if no conversion could be performed (e.g., empty string, non-numeric)
            throw;
        } catch (const std::out_of_range& oor) {
            // Re-throw if the value is out of the range of int
            throw;
        }

        if (pos != str.length()) {
            throw std::invalid_argument("String contains trailing characters that are not part of a valid integer.");
        }

        return parsed_value;
    }

    bool parseBool(const std::string& str) {
        if (str == "true" || str == "1") {
            return true;
        } else if (str == "false" || str == "0") {
            return false;
        } else {
            throw std::invalid_argument("Invalid boolean string: " + str);
        }
    }

    std::pair<Date, Date> parseDateRange(const std::string& dateStr, bool& hasTime, int timezoneOffset) {
        std::pair<Date, Date> dateRange;

        std::regex YYYYMMDD("^(\\d{4})-(\\d{2})-(\\d{2})$");
        std::regex YYYYMMDDHHMM("^(\\d{4})-(\\d{2})-(\\d{2}) (\\d{2}):(\\d{2})$");
        std::regex YYYYMMDDRange("^(\\d{4})-(\\d{2})-(\\d{2}):(\\d{4})-(\\d{2})-(\\d{2})$");
        std::regex HHMMRange("^(\\d{2}):(\\d{2})-(\\d{2}):(\\d{2})$");
        std::regex YYYYMMDD_HHMMRange("^(\\d{4})-(\\d{2})-(\\d{2}) (\\d{2}):(\\d{2})-(\\d{2}):(\\d{2})$");
        std::regex YYYYMMDDHHMMRange("^(\\d{4})-(\\d{2})-(\\d{2}) (\\d{2}):(\\d{2})-(\\d{4})-(\\d{2})-(\\d{2}) (\\d{2}):(\\d{2})$");

        if (std::regex_match(dateStr, YYYYMMDD)) {
            // YYYY-MM-DD
            dateRange.first = Date::fromString(dateStr, hasTime);
            dateRange.second = dateRange.first;
            dateRange.second.addDays(1); // default duration
        } else if (std::regex_match(dateStr, YYYYMMDDHHMM)) {
            // YYYY-MM-DD HH:MM
            dateRange.first = Date::fromString(dateStr, hasTime);
            dateRange.second = dateRange.first;
            dateRange.second.addMinutes(30); // default duration
        } else if (std::regex_match(dateStr, YYYYMMDDRange)) {
            // YYYY-MM-DD:YYYY-MM-DD
            size_t colonPos = dateStr.find(':');
            dateRange.first = Date::fromString(dateStr.substr(0, colonPos), hasTime);
            dateRange.second = Date::fromString(dateStr.substr(colonPos + 1), hasTime);
            dateRange.second.addDays(1); // the end date is inclusive
        } else if (std::regex_match(dateStr, HHMMRange)) {
            // HH:MM-HH:MM
            size_t colonPos = dateStr.find('-');
            dateRange.first = Date::fromString(dateStr.substr(0, colonPos), hasTime);
            dateRange.second = Date::fromString(dateStr.substr(colonPos + 1), hasTime);
            if (dateRange.second <= dateRange.first) {
                dateRange.second.addDays(1); // e.g. 22:00-01:00 ends on the next day
            }
        } else if (std::regex_match(dateStr, YYYYMMDD_HHMMRange)) {
            // YYYY-MM-DD HH:MM-HH:MM
            dateRange.first = Date::fromString(dateStr.substr(0, 16), hasTime);
            Date endTime = Date::fromString(dateStr.substr(17), hasTime);
            dateRange.second = Date(endTime.getMinute(), endTime.getHour(),
                                    dateRange.first.getDay(), dateRange.first.getMonth(), dateRange.first.getYear());
            if (dateRange.second <= dateRange.first) {
                dateRange.second.addDays(1); // e.g. 22:00-01:00 ends on the next day
            }
        } else if (std::regex_match(dateStr, YYYYMMDDHHMMRange)) {
            // YYYY-MM-DD HH:MM-YYYY-MM-DD HH:MM
            dateRange.first = Date::fromString(dateStr.substr(0, 16), hasTime);
            dateRange.second = Date::fromString(dateStr.substr(17), hasTime);
        } else {
            throw std::invalid_argument("Invalid date format. Supported formats: \n"
                "YYYY-MM-DD, YYYY-MM-DD HH:MM, YYYY-MM-DD:YYYY-MM-DD, HH:MM-HH:MM, YYYY-MM-DD HH:MM-HH:MM, YYYY-MM-DD HH:MM-YYYY-MM-DD HH:MM");
        }

        if (dateRange.second < dateRange.first) {
            throw std::invalid_argument("Invalid date range: the end is before the start.");
        }

        dateRange.first.assumeTimezoneOffset(timezoneOffset);
        dateRange.second.assumeTimezoneOffset(timezoneOffset);
        return dateRange;
    }

    bool isInViewRange(const Date& startBound, const Date& endBound, const Date& startDate, const Date& endDate, bool isAllDay) {
        (void)isAllDay;
        // Intervals overlap when each one starts before the other one ends.
        // This also covers events that span the whole range.
        if (startBound == endBound) {
            return startDate <= startBound && startBound < endDate; // a single instant
        }
        return startDate < endBound && startBound < endDate;
    }
} // namespace Utils
