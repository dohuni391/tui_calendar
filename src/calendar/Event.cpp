#include "calendar/Event.hpp"
#include "Utils.hpp"

#include <climits>
#include <cstring>
#include <sstream>
#include <stdexcept>
#include <algorithm>
#include <set>

Event::Event(const std::string& title, const std::string& description, Date startDate, Date endDate, int priority, bool isAllDay, bool isPublic, const RecurrenceRule& rule, const std::string& ownerUsername, int timezoneOffset)
    : _title(title), _description(description), _priority(priority), _isPublic(isPublic), _rule(rule), _isAllDay(isAllDay), _ownerUsername(ownerUsername), _timezoneOffset(timezoneOffset) {

    // The given dates are wall-clock times in the given timezone offset.
    startDate.assumeTimezoneOffset(timezoneOffset);
    endDate.assumeTimezoneOffset(timezoneOffset);

    if (_isAllDay) {
        startDate.setHour(0);
        startDate.setMinute(0);
        endDate.setHour(0);
        endDate.setMinute(0);
        // For an all-day event, endDate should be the start of the next day.
        // If the provided endDate is on or before startDate (after time adjustment),
        // set it to startDate + 1 day.
        if (startDate >= endDate) {
            endDate = startDate; // Start with endDate being the same day at 00:00
            endDate.addDays(1);   // Advance to the next day at 00:00
        }
    } else {
        // For timed events, end must be strictly after start.
        if (startDate >= endDate) {
            endDate = startDate; // Start with endDate being the same day at 00:00
            endDate.addMinutes(30); // Advance to the next hour
        }
    }
    
    _startDate = startDate;
    _endDate = endDate;

    _durationInMinutes = Date::GetMinutesBetween(startDate, endDate);
    if (_durationInMinutes == INT_MAX) {
        throw std::invalid_argument("Event duration is too long.");
    }

    if (_priority < 0 || _priority > 9) { // Moved priority validation here as it's independent of date logic
        _priority = 0; // Default priority
    }
}

std::vector<Date> Event::getRecurrenceDates() const {
    std::vector<Date> result;
    if (_rule.getFrequency() == RecurrenceRule::Frequency::NONE) {
        result.push_back(_startDate);
        return result;
    }

    Date currentDate = _startDate;
    int count = 0;
    int interval = _rule.getInterval();
    auto ends = _rule.getEnds();
    int maxCount = ends == RecurrenceRule::Ends::COUNT ? _rule.getCount() : RecurrenceRule::MAX_COUNT;
    Date until = ends == RecurrenceRule::Ends::UNTIL ? _rule.getEndDate() : RecurrenceRule::MAX_DATE;
    until.addDays(1); // To include the end date in the range

    auto isValid = [&](const Date& date) {
        return (count < maxCount) && (date <= until);
    };

    auto addIfValid = [&](const Date& date) {
        if (!isValid(date)) return false;
        result.push_back(date);
        ++count;
        return true;
    };

    using Freq = RecurrenceRule::Frequency;
    switch (_rule.getFrequency()) {
        case Freq::DAILY: {
            while (isValid(currentDate)) {
                addIfValid(currentDate);
                currentDate.addDays(interval);
            }
            break;
        }
        case Freq::WEEKLY: {
            std::array<bool, 7> days = _rule.getDaysOfWeekArray();
            if (std::all_of(days.begin(), days.end(), [](bool b) { return !b; })) {
                days[currentDate.getDayOfWeek()] = true;
            }
            while (isValid(currentDate)) {
                Date weekStart = currentDate;
                for (int i = 0; i < 7; ++i) {
                    Date date = weekStart;
                    date.addDays(i);
                    if (days[date.getDayOfWeek()]) {
                        if (!addIfValid(date)) return result;
                    }
                }
                currentDate.addDays(interval * 7);
            }
            break;
        }
        case Freq::MONTHLY:
        case Freq::YEARLY: {
            int yearsToAdd = 0;
            int monthsToAdd = 0;
            if (_rule.getFrequency() == Freq::YEARLY) {
                yearsToAdd = interval;
            } else {
                monthsToAdd = interval;
            }

            RecurrenceRule::By by = _rule.getBY();
            std::set<int> monthDays = _rule.getDaysOfMonth();
            std::set<std::pair<int, int>> weekDays = _rule.getDaysOfWeek();

            while (isValid(currentDate)) {
                Date base = currentDate;
                base.setDay(1);
                if (_rule.getFrequency() == Freq::YEARLY) base.setMonth(_rule.getMonth() == 0 ? currentDate.getMonth() : _rule.getMonth());

                // Collect this period's candidate dates, then add them in chronological order.
                std::vector<Date> candidates;
                if (by == RecurrenceRule::By::DATE) {
                    if (monthDays.empty()) monthDays.insert(_startDate.getDay());
                    for (int d : monthDays) {
                        if (d < 1 || d > base.getDaysInMonth()) continue;
                        Date temp = base;
                        temp.setDay(d);
                        candidates.push_back(temp);
                    }
                } else {
                    if (weekDays.empty()) {
                        weekDays.insert({_startDate.getDayOfWeekIndexInMonth(), _startDate.getDayOfWeek()});
                    }
                    int daysInMonth = base.getDaysInMonth();
                    for (const auto& [nth, dow] : weekDays) {
                        int countDay = 0;
                        for (int d = 1; d <= daysInMonth; ++d) {
                            Date temp = base;
                            temp.setDay(d);
                            if (temp.getDayOfWeek() != dow) continue;
                            ++countDay;
                            bool matches;
                            if (nth == 0) {
                                matches = true; // e.g. "MO": every Monday of the month
                            } else if (nth > 0) {
                                matches = (countDay == nth);
                            } else {
                                // Negative: count from the end of the month (-1 = last)
                                int fromEnd = (daysInMonth - d) / 7 + 1;
                                matches = (fromEnd == -nth);
                            }
                            if (matches) candidates.push_back(temp);
                        }
                    }
                }
                std::sort(candidates.begin(), candidates.end());
                for (const Date& candidate : candidates) {
                    if (candidate < _startDate) continue; // occurrences never precede the start date
                    if (!addIfValid(candidate)) return result;
                }
                if (monthsToAdd > 0) currentDate.addMonths(monthsToAdd);
                else currentDate.addYears(yearsToAdd);
            }
            break;
        }
        default:
            break;
    }

    return result;
}

bool Event::isOverlapping(const Event& other) const {
    // Compare every occurrence of this event with every occurrence of the other event.
    // Non-recurring events have exactly one occurrence (their start date).
    auto toIntervals = [](const Event& e) {
        std::vector<std::pair<long long, long long>> intervals;
        for (const Date& start : e.getRecurrenceDates()) {
            long long s = start.toUtcMinutes();
            intervals.emplace_back(s, s + e.getDuration());
        }
        return intervals;
    };

    auto mine = toIntervals(*this);
    auto theirs = toIntervals(other);
    for (const auto& [aStart, aEnd] : mine) {
        for (const auto& [bStart, bEnd] : theirs) {
            if (aStart < bEnd && aEnd > bStart) {
                return true;
            }
        }
    }
    return false;
}

void Event::convertTimezone(int offset) {
    _timezoneOffset = offset;
    if (_isAllDay) {
        _startDate.assumeTimezoneOffset(offset);
        _endDate.assumeTimezoneOffset(offset);
    } else {
        _startDate.setTimezoneOffset(offset);
        _endDate.setTimezoneOffset(offset);
    }
}

void Event::setTitle(const std::string& title) {
    _title = title;
    if (_title.empty()) {
        throw std::invalid_argument("Title cannot be empty");
    }
}
void Event::setPriority(int priority) {
    _priority = (priority >= 0 && priority <= 9) ? priority : 0;
}
void Event::setIsAllDay(bool isAllDay) {
    _isAllDay = isAllDay;
    if (_isAllDay) {
        _startDate.setHour(0);
        _startDate.setMinute(0);
        _endDate.setHour(0);
        _endDate.setMinute(0);
    }
}
void Event::setStartDate(const Date& startDate) {
    _startDate = startDate;
    _durationInMinutes = Date::GetMinutesBetween(_startDate, _endDate);
}
void Event::setEndDate(const Date& endDate) {
    _endDate = endDate;
    _durationInMinutes = Date::GetMinutesBetween(_startDate, _endDate);
}

const std::string Event::toIcalendarString() const {
    std::string icalString = "BEGIN:VEVENT\n";
    icalString += "SUMMARY:" + _title + "\n";
    icalString += "DESCRIPTION:" + _description + "\n";
    if (_isAllDay) {
        icalString += "DTSTART;VALUE=DATE:" + _startDate.toIcalendarDateString() + "\n";
        icalString += "DTEND;VALUE=DATE:" + _endDate.toIcalendarDateString() + "\n";
    } else {
        icalString += "DTSTART:" + _startDate.toIcalendarDateTimeString() + "\n";
        icalString += "DTEND:" + _endDate.toIcalendarDateTimeString() + "\n";
    }
    icalString += "CLASS:";
    if (_isPublic) {
        icalString += "PUBLIC\n";
    } else {
        icalString += "PRIVATE\n";
    }
    icalString += "PRIORITY:" + std::to_string(_priority) + "\n";
    if (_rule.getFrequency() != RecurrenceRule::Frequency::NONE) {
        icalString += "RRULE:" + _rule.toIcalendarString() + "\n";
    }
    icalString += "END:VEVENT\n";
    return icalString;
}
Event Event::fromIcalendarString(const std::string& icalString) {
    Event event;
    size_t pos = 0;
    while (pos < icalString.length()) {
        size_t nextLine = icalString.find('\n', pos);
        if (nextLine == std::string::npos) {
            nextLine = icalString.length();
        }
        std::string line = icalString.substr(pos, nextLine - pos);
        pos = nextLine + 1;

        if (line.find("SUMMARY:") == 0) {
            event.setTitle(line.substr(8));
        } else if (line.find("DESCRIPTION:") == 0) {
            event.setDescription(line.substr(12));
        } else if (line.find("DTSTART;VALUE=DATE:") == 0) {
            event.setStartDate(Date::fromIcalendarString(line.substr(19))); // Length of "DTSTART;VALUE=DATE:"
            event.setIsAllDay(true);
        } else if (line.find("DTSTART:") == 0) { // Must be after the more specific "DTSTART;VALUE=DATE:" check
            event.setStartDate(Date::fromIcalendarString(line.substr(8))); // Length of "DTSTART:"
            event.setIsAllDay(false);
        } else if (line.find("DTEND;VALUE=DATE:") == 0) {
            event.setEndDate(Date::fromIcalendarString(line.substr(17))); // Length of "DTEND;VALUE=DATE:"
            // Assuming DTSTART has already correctly set the isAllDay flag.
            // If DTSTART indicated an all-day event, DTEND should also be a date.
        } else if (line.find("DTEND:") == 0) { // Must be after the more specific "DTEND;VALUE=DATE:" check
            event.setEndDate(Date::fromIcalendarString(line.substr(6))); // Length of "DTEND:"
        } else if (line.find("CLASS:") == 0) {
            std::string classType = line.substr(6);
            if (classType == "PUBLIC") {
                event.setIsPublic(true);
            } else if (classType == "PRIVATE") {
                event.setIsPublic(false);
            }
        } else if (line.find("PRIORITY:") == 0) {
            event.setPriority(utils::parseInt(line.substr(9)));
        } else if (line.find("RRULE:") == 0) {
            event.setRecurrenceRule(RecurrenceRule::fromIcalendarString(line.substr(6)));
        }
    }
    return event;
}

std::vector<char> Event::toBinary() const {
    std::vector<char> data;

    // Serialize primitive types and strings
    size_t titleSize = _title.size();
    data.insert(data.end(), reinterpret_cast<const char*>(&titleSize), reinterpret_cast<const char*>(&titleSize) + sizeof(size_t));
    data.insert(data.end(), _title.begin(), _title.end());

    size_t descriptionSize = _description.size();
    data.insert(data.end(), reinterpret_cast<const char*>(&descriptionSize), reinterpret_cast<const char*>(&descriptionSize) + sizeof(size_t));
    data.insert(data.end(), _description.begin(), _description.end());

    data.insert(data.end(), reinterpret_cast<const char*>(&_priority), reinterpret_cast<const char*>(&_priority) + sizeof(int));
    data.insert(data.end(), reinterpret_cast<const char*>(&_isAllDay), reinterpret_cast<const char*>(&_isAllDay) + sizeof(bool));
    data.insert(data.end(), reinterpret_cast<const char*>(&_isPublic), reinterpret_cast<const char*>(&_isPublic) + sizeof(bool));

    // Serialize owner username
    size_t usernameSize = _ownerUsername.size();
    data.insert(data.end(), reinterpret_cast<const char*>(&usernameSize), reinterpret_cast<const char*>(&usernameSize) + sizeof(size_t));
    data.insert(data.end(), _ownerUsername.begin(), _ownerUsername.end());

    // Serialize Date objects
    // Dates are stored in UTC so that files are independent of the viewing timezone
    // (all-day events are bound to calendar days, so they keep their clock time).
    Date startUtc = _startDate;
    Date endUtc = _endDate;
    if (_isAllDay) {
        startUtc.assumeTimezoneOffset(0);
        endUtc.assumeTimezoneOffset(0);
    } else {
        startUtc.setTimezoneOffset(0);
        endUtc.setTimezoneOffset(0);
    }
    std::vector<char> startDateBinary = startUtc.toBinary();
    data.insert(data.end(), startDateBinary.begin(), startDateBinary.end());

    std::vector<char> endDateBinary = endUtc.toBinary();
    data.insert(data.end(), endDateBinary.begin(), endDateBinary.end());

    // Serialize RecurrenceRule object
    std::vector<char> ruleBinary = _rule.toBinary();
    data.insert(data.end(), ruleBinary.begin(), ruleBinary.end());

    return data;
}
Event Event::fromBinary(const std::vector<char>& data) {
    size_t offset = 0;
    auto need = [&](size_t bytes) {
        if (bytes > data.size() || offset > data.size() - bytes) {
            throw std::runtime_error("Corrupt event data.");
        }
    };

    // Deserialize title
    size_t titleSize;
    need(sizeof(size_t));
    memcpy(&titleSize, data.data() + offset, sizeof(size_t));
    offset += sizeof(size_t);
    need(titleSize);
    std::string title(data.data() + offset, data.data() + offset + titleSize);
    offset += titleSize;

    // Deserialize description
    size_t descriptionSize;
    need(sizeof(size_t));
    memcpy(&descriptionSize, data.data() + offset, sizeof(size_t));
    offset += sizeof(size_t);
    need(descriptionSize);
    std::string description(data.data() + offset, data.data() + offset + descriptionSize);
    offset += descriptionSize;
    
    // Deserialize primitive types
    int priority;
    need(sizeof(int));
    memcpy(&priority, data.data() + offset, sizeof(int));
    offset += sizeof(int);

    bool isAllDay;
    need(sizeof(bool));
    memcpy(&isAllDay, data.data() + offset, sizeof(bool));
    offset += sizeof(bool);

    bool isPublic;
    need(sizeof(bool));
    memcpy(&isPublic, data.data() + offset, sizeof(bool));
    offset += sizeof(bool);
    
    // Deserialize owner username
    size_t usernameSize;
    need(sizeof(size_t));
    memcpy(&usernameSize, data.data() + offset, sizeof(size_t));
    offset += sizeof(size_t);
    need(usernameSize);
    std::string ownerUsername(data.data() + offset, data.data() + offset + usernameSize);
    offset += usernameSize;

    // Deserialize Date objects
    // Assuming Date::fromBinary knows its own size or handles it internally
    need(2 * 6 * sizeof(int));
    std::vector<char> startDateData(data.begin() + offset, data.begin() + offset + 6 * sizeof(int)); // Size of Date binary data
    Date startDate = Date::fromBinary(startDateData);
    offset += startDateData.size();

    std::vector<char> endDateData(data.begin() + offset, data.begin() + offset + 6 * sizeof(int)); // Size of Date binary data
    Date endDate = Date::fromBinary(endDateData);
    offset += endDateData.size();

    // Deserialize RecurrenceRule object
    // Assuming RecurrenceRule::fromBinary knows its own size or handles it internally
    std::vector<char> ruleData(data.begin() + offset, data.end());
    RecurrenceRule rule = RecurrenceRule::fromBinary(ruleData);

    return Event(title, description, startDate, endDate, priority, isAllDay, isPublic, rule, ownerUsername, startDate.getTimezoneOffset());
}

bool Event::operator==(const Event& other) const {
    return _title == other._title && _description == other._description && _priority == other._priority &&
           _isAllDay == other._isAllDay && _startDate == other._startDate && _endDate == other._endDate &&
           _rule == other._rule && _ownerUsername == other._ownerUsername;
}
bool Event::operator!=(const Event& other) const {
    return !(*this == other);
}
bool Event::operator<(const Event& other) const {
    if (_startDate != other._startDate) {
        return _startDate < other._startDate;
    }
    if (_priority != other._priority) {
        return (_priority == 0) ? false : ((other._priority == 0) ? true : (_priority > other._priority));
    }
    return _endDate < other._endDate;
}
bool Event::operator>(const Event& other) const {
    return other < *this;
}
bool Event::operator<=(const Event& other) const {
    return !(*this > other);
}
bool Event::operator>=(const Event& other) const {
    return !(*this < other);
}

std::string formattedDateRange(const Event& event) {
    std::ostringstream oss;
    if (event.isAllDay()) {
        oss << event.getStartDate().toString("YYYY-MM-DD");
        if (event.getDuration() > 1440) {
            oss << " ~ " << event.getEndDate().toString("YYYY-MM-DD");
        }
    } else {
        oss << event.getStartDate().toString("YYYY-MM-DD HH:MM");
        if (event.getStartDate().isSameDay(event.getEndDate())) {
            oss << " ~ " << event.getEndDate().toString("HH:MM");
        } else {
            oss << " ~ " << event.getEndDate().toString("YYYY-MM-DD HH:MM");
        }
    }
    return oss.str();
}

std::ostream& operator<<(std::ostream& os, const Event& event) {
    os  << formattedDateRange(event) << ": "
        << "\"" << event.getTitle() << "\" ";
    
    if (event.hasDescription()) {
        os << event.getDescription() << " ";
    }

    if (event.getPriority() != 0) {
        os << "[Priority: " << event.getPriority() << "] ";
    }

    // Indicate if this is a recurring event
    if (event.getRecurrenceRule().getFrequency() != RecurrenceRule::Frequency::NONE) {
        os << "[Recurring:" << event.getRecurrenceRule().toIcalendarString() << "] ";
    }

    if (event.isPublic()) {
        os << "[Public:" << event.getOwnerUsername() << "] ";
    }

    if (event.getStartDate().getTimezoneOffset() != 0) {
        os << "[Timezone Offset: " << event.getStartDate().getTimezoneOffset() << "]";
    }

    return os;
}