#include "calendar/RecurrenceRule.hpp"
#include "Utils.hpp"

#include <map>
#include <sstream>

const Date RecurrenceRule::MAX_DATE = Date(1,1,3000);
const int RecurrenceRule::MAX_COUNT = 1000;

RecurrenceRule::RecurrenceRule(int interval, Frequency frequency, int month, By by, std::set<int> daysOfMonth, std::set<DayOfWeek> daysOfWeekArray, Ends ends, int count, Date endDate) 
: _interval(interval), _frequency(frequency), _daysOfWeek(daysOfWeekArray), _daysOfMonth(daysOfMonth), _by(by), _month(month), _ends(ends), _count(count), _endDate(endDate) {
    if (interval <= 0) {
        throw std::invalid_argument("Interval must be positive.");
    }

    if (month < 0 || month > 12) {
        throw std::invalid_argument("Month must be between 0 and 12.");
    }

    if (count < 0) {
        throw std::invalid_argument("Count must be non-negative.");
    }
}
RecurrenceRule::RecurrenceRule(int interval, Frequency frequency, Ends ends, int count, Date endDate)
    : RecurrenceRule(interval, frequency, 0, By::DATE, {}, {}, ends, count, endDate) {}
RecurrenceRule::RecurrenceRule(int interval, Frequency frequency, std::array<bool, 7> daysOfWeekArray, Ends ends, int count, Date endDate)
    : RecurrenceRule(interval, frequency, 0, By::DATE, {}, {}, ends, count, endDate) {
    for (int i = 0; i < 7; ++i) {
        if (daysOfWeekArray[i]) {
            _daysOfWeek.insert({1, i}); // Assuming 1st occurrence of the week
        }
    }
}
RecurrenceRule::RecurrenceRule(int interval, Frequency frequency, By by, std::set<int> daysOfMonth, std::set<DayOfWeek> daysOfWeekArray, Ends ends, int count, Date endDate)
    : RecurrenceRule(interval, frequency, 0, by, daysOfMonth, daysOfWeekArray, ends, count, endDate) {}

const std::array<bool, 7> RecurrenceRule::getDaysOfWeekArray() const {
    std::array<bool, 7> daysOfWeekArray = { false, false, false, false, false, false, false };
    for (const auto& day : _daysOfWeek) {
        daysOfWeekArray[day.second] = true;
    }
    return daysOfWeekArray;
}

void RecurrenceRule::setInterval(int interval) {
    if (interval <= 0) {
        throw std::invalid_argument("Interval must be positive.");
    }
    _interval = interval;
}
void RecurrenceRule::setFrequency(Frequency frequency) {
    _frequency = frequency;
    if (_frequency == Frequency::NONE) {
        _ends = Ends::NEVER;
        _count = 0;
        _endDate = Date();
        _daysOfMonth.clear();
        _daysOfWeek.clear();
        _month = 0;
    }
}
void RecurrenceRule::setEnds(Ends ends) {
    _ends = ends;
    if (_ends == Ends::COUNT) {
        _count = 1; // Default count
    } else if (_ends == Ends::UNTIL) {
        _count = 0; // No count when UNTIL is set
    }
}
void RecurrenceRule::setCount(int count) {
    if (count < 0) {
        throw std::invalid_argument("Count must be non-negative.");
    }
    _count = count;
}
void RecurrenceRule::setEndDate(const Date& endDate) {
    _endDate = endDate;
}
void RecurrenceRule::setBY(By by) {
    _by = by;
    if (_by == By::DATE) {
        _daysOfWeek.clear(); // Clear days of week if BY is set to DATE
    } else if (_by == By::DAY) {
        _daysOfMonth.clear(); // Clear days of month if BY is set to DAY
    }
}

void RecurrenceRule::setDaysOfMonth(const std::set<int>& daysOfMonth) {
    _daysOfMonth = daysOfMonth;
}
void RecurrenceRule::addDaysOfMonth(int dayOfMonth) {
    _daysOfMonth.insert(dayOfMonth);
}
void RecurrenceRule::removeDaysOfMonth(int dayOfMonth) {
    _daysOfMonth.erase(dayOfMonth);
}

void RecurrenceRule::setDaysOfWeek(const std::set<DayOfWeek>& daysOfWeek) {
    _daysOfWeek = daysOfWeek;
}
void RecurrenceRule::addDaysOfWeek(const DayOfWeek& dayOfWeek) {
    _daysOfWeek.insert(dayOfWeek);
}
void RecurrenceRule::removeDaysOfWeek(const DayOfWeek& dayOfWeek) {
    _daysOfWeek.erase(dayOfWeek);
}

void RecurrenceRule::setMonth(int month) {
    if (month < 1 || month > 12) {
        throw std::invalid_argument("Month must be between 1 and 12.");
    }
    _month = month;
}

const std::string RecurrenceRule::toIcalendarString() const {
    if (_frequency == Frequency::NONE) {
        return "";
    }
    
    static const std::map<Frequency, std::string> freqMap = {
        {Frequency::DAILY, "DAILY"},
        {Frequency::WEEKLY, "WEEKLY"},
        {Frequency::MONTHLY, "MONTHLY"},
        {Frequency::YEARLY, "YEARLY"}
    };

    static const std::array<std::string, 7> dayOfWeekStr = {
        "SU", "MO", "TU", "WE", "TH", "FR", "SA"
    };
    
    std::stringstream ss;

    ss << "FREQ=" << freqMap.at(_frequency);
    ss << ";INTERVAL=" << getInterval();

    if (_frequency == Frequency::WEEKLY) {
        ss << ";BYDAY=";
        const auto& daysOfWeek = getDaysOfWeekArray();
        bool isFirst = true;
        for (int i = 0; i < 7; ++i) {
            if (daysOfWeek[i]) {
                ss << (isFirst ? "" : ",") << dayOfWeekStr[i];
                isFirst = false;
            }
        }
    } else if (_frequency== Frequency::MONTHLY) {
        if (_by == By::DAY) {
            const auto& daysOfWeek = getDaysOfWeek();
            ss << ";BYDAY=";
            for (const auto& dayOfWeek : daysOfWeek) {
                ss << (dayOfWeek == *daysOfWeek.begin() ? "" : ",") << dayOfWeek.first << dayOfWeekStr[dayOfWeek.second];
            }
        } else if (_by == By::DATE) {
            const auto& daysOfMonth = getDaysOfMonth();
            ss << ";BYMONTHDAY=";
            for (const auto& day : daysOfMonth) {
                ss << (day == *daysOfMonth.begin() ? "" : ",") << day;
            }
        }
    } else if (_frequency == Frequency::YEARLY) {
        ss << ";BYMONTH=" << _month;
        if (_by == By::DAY) {
            const auto& daysOfWeek = getDaysOfWeek();
            ss << ";BYDAY=";
            for (const auto& day : daysOfWeek) {
                ss << (day == *daysOfWeek.begin() ? "" : ",") << day.first << dayOfWeekStr[day.second];
            }

        } else if (_by == By::DATE) {
            const auto& daysOfMonth = getDaysOfMonth();
            ss << ";BYMONTHDAY=";
            for (const auto& day : daysOfMonth) {
                ss << (day == *daysOfMonth.begin() ? "" : ",") << day;
            }
        }
    }

    if (_ends == Ends::COUNT) {
        ss << ";COUNT=" << _count;
    } else if (_ends == Ends::UNTIL) {
        ss << ";UNTIL=" << _endDate.toIcalendarDateTimeString();
    }

    return ss.str();
}
RecurrenceRule RecurrenceRule::fromIcalendarString(const std::string& rruleString) {
    RecurrenceRule rule;
    size_t pos = 0;
    while (pos < rruleString.length()) {
        size_t nextSemiColon = rruleString.find(';', pos);
        if (nextSemiColon == std::string::npos) {
            nextSemiColon = rruleString.length();
        }
        std::string part = rruleString.substr(pos, nextSemiColon - pos);
        size_t equalsPos = part.find('=');
        if (equalsPos != std::string::npos) {
            std::string key = part.substr(0, equalsPos);
            std::string value = part.substr(equalsPos + 1);

            if (key == "FREQ") {
                if (value == "DAILY") rule.setFrequency(Frequency::DAILY);
                else if (value == "WEEKLY") rule.setFrequency(Frequency::WEEKLY);
                else if (value == "MONTHLY") rule.setFrequency(Frequency::MONTHLY);
                else if (value == "YEARLY") rule.setFrequency(Frequency::YEARLY);
                else rule.setFrequency(Frequency::NONE);
            } else if (key == "INTERVAL") {
                try {
                    rule.setInterval(utils::parseInt(value));
                } catch (const std::invalid_argument& ia) {
                    rule.setInterval(1); // Default interval
                } catch (const std::out_of_range& oor) {
                    rule.setInterval(1); // Default interval
                }
            } else if (key == "COUNT") {
                rule.setEnds(Ends::COUNT);
                try {
                    rule.setCount(utils::parseInt(value));
                } catch (const std::invalid_argument& ia) {
                    rule.setCount(1); // Default count
                } catch (const std::out_of_range& oor) {
                    rule.setCount(1); // Default count
                }
            } else if (key == "UNTIL") {
                rule.setEnds(Ends::UNTIL);
                rule.setEndDate(Date::fromIcalendarString(value)); // Assuming DTSTART/DTEND like format for UNTIL
            } else if (key == "BYDAY") {
                rule.setBY(By::DAY);
                rule.setDaysOfWeek({}); // Clear existing days of week

                // Define mapping from day string to index (0=SU, ..., 6=SA)
                // This array mirrors the one in toIcalendarString for consistency.
                const std::array<std::string, 7> dayStrArray = {
                    "SU", "MO", "TU", "WE", "TH", "FR", "SA"
                };

                size_t currentPos = 0;
                while (currentPos < value.length()) {
                    size_t nextCommaPos = value.find(',', currentPos);
                    if (nextCommaPos == std::string::npos) {
                        nextCommaPos = value.length();
                    }
                    std::string dayPart = value.substr(currentPos, nextCommaPos - currentPos);

                    // Move to the next part for the next iteration
                    currentPos = nextCommaPos + 1;

                    if (dayPart.empty()) {
                        continue;
                    }

                    int nth = 0; // Default: 0 means not specified (e.g., "MO" implies every Monday in context)
                    std::string dayAbbrStr;
                    int dayIndex = -1;

                    if (dayPart.length() >= 2) {
                        // The day abbreviation is the last two characters (e.g., "MO", "SU")
                        dayAbbrStr = dayPart.substr(dayPart.length() - 2);
                        
                        // The part before the day abbreviation is the Nth specifier (e.g., "1", "-2")
                        std::string potentialNthStr = dayPart.substr(0, dayPart.length() - 2);
                        
                        if (!potentialNthStr.empty()) {
                            try {
                                nth = utils::parseInt(potentialNthStr);
                            } catch (const std::invalid_argument& /*ia*/) {
                                // Malformed Nth specifier (e.g., "AXMO"), skip this dayPart
                                continue;
                            } catch (const std::out_of_range& /*oor*/) {
                                // Nth specifier out of range, skip this dayPart
                                continue;
                            }
                        }
                        // If potentialNthStr is empty (e.g., "MO"), nth remains 0.

                        // Find the index for the day abbreviation
                        for (int i = 0; i < static_cast<int>(dayStrArray.size()); ++i) {
                            if (dayAbbrStr == dayStrArray[i]) {
                                dayIndex = i; // 0 for SU, 1 for MO, ...
                                break;
                            }
                        }
                    } else {
                        // dayPart is too short to be a valid specifier (e.g., "S"), skip.
                        continue;
                    }
                    
                    if (dayIndex != -1) { // A valid day abbreviation was found
                        rule.addDaysOfWeek({nth, dayIndex});
                    } else {
                        // Invalid day abbreviation (e.g., "1XX" or just "XX"), skip.
                        // This case is reached if dayPart.length() >= 2 but dayAbbrStr is not in dayStrArray.
                    }
                }
            } else if (key == "BYMONTHDAY") {
                rule.setBY(By::DATE);
                // Simplified: assumes comma-separated list of days
                rule.setDaysOfMonth({});
                size_t mdPos = 0;
                while(mdPos < value.length()){
                    size_t nextComma = value.find(',', mdPos);
                    if(nextComma == std::string::npos) nextComma = value.length();
                    try {
                        rule.addDaysOfMonth(utils::parseInt(value.substr(mdPos, nextComma - mdPos)));
                    } catch (const std::invalid_argument& ia) {
                        // skip invalid day
                    } catch (const std::out_of_range& oor) {
                        // skip out of range day
                    }
                    mdPos = nextComma + 1;
                }
            } else if (key == "BYMONTH") {
                 try {
                    rule.setMonth(utils::parseInt(value));
                } catch (const std::invalid_argument& ia) {
                    rule.setMonth(1); // Default / invalid
                } catch (const std::out_of_range& oor) {
                    rule.setMonth(1); // Default / invalid
                }
            }
        }
        pos = nextSemiColon + 1;
    }
    return rule;
}

std::vector<char> RecurrenceRule::toBinary() const {
    std::vector<char> data;

    // Serialize simple members
    data.insert(data.end(), reinterpret_cast<const char*>(&_interval), reinterpret_cast<const char*>(&_interval) + sizeof(int));
    data.insert(data.end(), reinterpret_cast<const char*>(&_frequency), reinterpret_cast<const char*>(&_frequency) + sizeof(Frequency));
    data.insert(data.end(), reinterpret_cast<const char*>(&_ends), reinterpret_cast<const char*>(&_ends) + sizeof(Ends));
    data.insert(data.end(), reinterpret_cast<const char*>(&_count), reinterpret_cast<const char*>(&_count) + sizeof(int));

    // Serialize Date object
    std::vector<char> endDateBinary = _endDate.toBinary();
    data.insert(data.end(), endDateBinary.begin(), endDateBinary.end());

    data.insert(data.end(), reinterpret_cast<const char*>(&_by), reinterpret_cast<const char*>(&_by) + sizeof(By));

    // Serialize std::vector<int> _daysOfMonth
    size_t daysOfMonthSize = _daysOfMonth.size();
    data.insert(data.end(), reinterpret_cast<const char*>(&daysOfMonthSize), reinterpret_cast<const char*>(&daysOfMonthSize) + sizeof(size_t));
    for (int day : _daysOfMonth) {
        data.insert(data.end(), reinterpret_cast<const char*>(&day), reinterpret_cast<const char*>(&day) + sizeof(int));
    }

    // Serialize std::vector<DayOfWeek> _daysOfWeek
    size_t daysOfWeekSize = _daysOfWeek.size();
    data.insert(data.end(), reinterpret_cast<const char*>(&daysOfWeekSize), reinterpret_cast<const char*>(&daysOfWeekSize) + sizeof(size_t));
    for (const auto& dayOfWeek : _daysOfWeek) {
        data.insert(data.end(), reinterpret_cast<const char*>(&dayOfWeek.first), reinterpret_cast<const char*>(&dayOfWeek.first) + sizeof(int));
        data.insert(data.end(), reinterpret_cast<const char*>(&dayOfWeek.second), reinterpret_cast<const char*>(&dayOfWeek.second) + sizeof(int));
    }

    data.insert(data.end(), reinterpret_cast<const char*>(&_month), reinterpret_cast<const char*>(&_month) + sizeof(int));

    return data;
}
RecurrenceRule RecurrenceRule::fromBinary(const std::vector<char>& data) {
    RecurrenceRule rule;
    size_t offset = 0;

    // Deserialize simple members
    memcpy(&rule._interval, data.data() + offset, sizeof(int));
    offset += sizeof(int);
    memcpy(&rule._frequency, data.data() + offset, sizeof(Frequency));
    offset += sizeof(Frequency);
    memcpy(&rule._ends, data.data() + offset, sizeof(Ends));
    offset += sizeof(Ends);
    memcpy(&rule._count, data.data() + offset, sizeof(int));
    offset += sizeof(int);

    // Deserialize Date object
    std::vector<char> endDateData(data.begin() + offset, data.begin() + offset + 6 * sizeof(int)); // Size of Date binary data
    rule._endDate = Date::fromBinary(endDateData);
    offset += endDateData.size();

    memcpy(&rule._by, data.data() + offset, sizeof(By));
    offset += sizeof(By);

    // Deserialize std::vector<int> _daysOfMonth
    size_t daysOfMonthSize;
    memcpy(&daysOfMonthSize, data.data() + offset, sizeof(size_t));
    offset += sizeof(size_t);
    for (size_t i = 0; i < daysOfMonthSize; ++i) {
        int day;
        memcpy(&day, data.data() + offset, sizeof(int));
        rule._daysOfMonth.insert(day);
        offset += sizeof(int);
    }

    // Deserialize std::vector<DayOfWeek> _daysOfWeek
    size_t daysOfWeekSize;
    memcpy(&daysOfWeekSize, data.data() + offset, sizeof(size_t));
    offset += sizeof(size_t);
    for (size_t i = 0; i < daysOfWeekSize; ++i) {
        std::pair<int, int> dayOfWeekPair;
        memcpy(&dayOfWeekPair.first, data.data() + offset, sizeof(int));
        offset += sizeof(int);
        memcpy(&dayOfWeekPair.second, data.data() + offset, sizeof(int));
        offset += sizeof(int);
        rule._daysOfWeek.insert(dayOfWeekPair);
    }

    memcpy(&rule._month, data.data() + offset, sizeof(int));
    offset += sizeof(int);

    return rule;
}

bool RecurrenceRule::operator==(const RecurrenceRule& other) const {
    // Initial check for frequency. If frequencies are different, rules cannot be equivalent.
    if (_frequency != other._frequency) {
        return false;
    }

    // If frequency is NONE, all such rules are considered equal (representing no recurrence).
    if (_frequency == Frequency::NONE) {
        return true;
    }

    // For active recurrences (frequency is not NONE), compare common properties.
    if (_interval != other._interval || _ends != other._ends) {
        return false;
    }

    // Compare properties related to the 'Ends' condition.
    if (_ends == Ends::COUNT) {
        if (_count != other._count) {
            return false;
        }
    } else if (_ends == Ends::UNTIL) {
        // Assumes Date class has a proper operator==.
        if (!(_endDate == other._endDate)) {
            return false;
        }
    }
    // If _ends == Ends::NEVER, no additional fields for 'Ends' are checked here.

    // Compare frequency-specific properties.
    switch (_frequency) {
        case Frequency::DAILY:
            // No further frequency-specific properties for DAILY.
            break;

        case Frequency::WEEKLY:
            // For WEEKLY, compare using getDaysOfWeekArray(), which should provide a
            // canonical representation of selected days (e.g., std::array<bool, 7>).
            // This relies on getDaysOfWeekArray() being implemented and returning a comparable type.
            if (this->getDaysOfWeekArray() != other.getDaysOfWeekArray()) {
                return false;
            }
            break;

        case Frequency::MONTHLY:
            if (_by != other._by) {
                return false;
            }
            if (_by == By::DATE) { // BYMONTHDAY
                // Compares lists of days of the month. std::vector::operator== is order-sensitive.
                if (_daysOfMonth != other._daysOfMonth) {
                    return false;
                }
            } else if (_by == By::DAY) { // BYDAY (e.g., 1MO, last SU)
                // Compares lists of (nth, day_of_week) pairs. std::vector::operator== is order-sensitive.
                if (_daysOfWeek != other._daysOfWeek) {
                    return false;
                }
            }
            break;

        case Frequency::YEARLY:
            if (_month != other._month) { // BYMONTH is always relevant for YEARLY.
                return false;
            }
            if (_by != other._by) {
                return false;
            }
            if (_by == By::DATE) { // BYMONTHDAY
                if (_daysOfMonth != other._daysOfMonth) { // Order-sensitive comparison.
                    return false;
                }
            } else if (_by == By::DAY) { // BYDAY
                if (_daysOfWeek != other._daysOfWeek) { // Order-sensitive comparison.
                    return false;
                }
            }
            break;
        case Frequency::NONE:
            // This case is handled at the beginning of the function.
            break;
    }

    // If all relevant checks passed, the rules are considered equal.
    return true;
}

std::ostream& operator<<(std::ostream& os, const RecurrenceRule& rule) {
    os << "RecurrenceRule:\n";
    os << "  Interval: " << rule._interval << "\n";
    os << "  Frequency: ";
    switch (rule._frequency) {
        case RecurrenceRule::Frequency::NONE: os << "NONE"; break;
        case RecurrenceRule::Frequency::DAILY: os << "DAILY"; break;
        case RecurrenceRule::Frequency::WEEKLY: os << "WEEKLY"; break;
        case RecurrenceRule::Frequency::MONTHLY: os << "MONTHLY"; break;
        case RecurrenceRule::Frequency::YEARLY: os << "YEARLY"; break;
        default: os << "UNKNOWN"; break;
    }
    os << "\n";
    os << "  Ends: ";
    switch (rule._ends) {
        case RecurrenceRule::Ends::NEVER: os << "NEVER"; break;
        case RecurrenceRule::Ends::COUNT: os << "COUNT"; break;
        case RecurrenceRule::Ends::UNTIL: os << "UNTIL"; break;
        default: os << "UNKNOWN"; break;
    }
    os << "\n";
    if (rule._ends == RecurrenceRule::Ends::COUNT) {
        os << "  Count: " << rule._count << "\n";
    }
    if (rule._ends == RecurrenceRule::Ends::UNTIL) {
        os << "  EndDate: " << rule._endDate << "\n";
    }

    if (rule._frequency == RecurrenceRule::Frequency::MONTHLY || rule._frequency == RecurrenceRule::Frequency::YEARLY) {
        os << "  BY: ";
        switch (rule._by) {
            case RecurrenceRule::By::DATE: os << "DATE"; break;
            case RecurrenceRule::By::DAY: os << "DAY"; break;
            default: os << "UNKNOWN"; break;
        }
        os << "\n";

        if (!rule._daysOfMonth.empty()) {
            os << "  DaysOfMonth: ";
            for (const auto& day : rule._daysOfMonth) {
                os << day << (day == *rule._daysOfMonth.rbegin() ? "" : ", ");
            }
            os << "\n";
        }

        if (!rule._daysOfWeek.empty()) {
            os << "  DaysOfWeek: ";
            for (const auto& day : rule._daysOfWeek) {
                os << "(" << day.first << ", " << day.second << ")" << (day == *rule._daysOfWeek.rbegin() ? "" : ", ");
            }
            os << "\n";
        }
    }

    if (rule._frequency == RecurrenceRule::Frequency::YEARLY) {
        os << "  Month: " << rule._month << "\n";
    }
    
    if (rule._frequency == RecurrenceRule::Frequency::WEEKLY) {
        if (!rule._daysOfWeek.empty()) {
            os << "  DaysOfWeek (Weekly): ";
            std::array<bool, 7> weeklyDays = rule.getDaysOfWeekArray();
            const char* dayNames[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
            bool first = true;
            for (int i = 0; i < 7; ++i) {
                if (weeklyDays[i]) {
                    if (!first) os << ", ";
                    os << dayNames[i];
                    first = false;
                    }
                }
            os << "\n";
        }
    }
    return os;
}