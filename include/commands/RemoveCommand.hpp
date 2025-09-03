#ifndef REMOVECOMMAND_HPP
#define REMOVECOMMAND_HPP

#include "Command.hpp"
#include "calendar/Calendar.hpp"
#include <string>
#include <vector>

class RemoveCommand : public Command {
private:
    Calendar& _calendar;
    std::string _title;
    bool _hasDateRange = false;
    std::pair<Date, Date> _dateRange;
    std::vector<Event> _matchedEvents;
    std::vector<Event> _removedEvents;
    bool _removed = false;

    std::vector<Date> getOccurrencesInRange(const Event& event) const;
    std::vector<Event> getMatchingEvents() const;

public:
    RemoveCommand(Calendar& calendar);
    void initializeArguments() override;
    void validateArguments() override;
    void execute() override;
    void undo() override;
    void redo() override;
    std::string getName() const override { return "remove"; }
    std::string getUniqueDescription() const override { return "remove \"Title\" [--date=<TIME_SPEC>]"; }

    std::vector<char> serialize() const override;
    void deserialize(const std::vector<char>& data, size_t offset) override;
};

#endif // REMOVECOMMAND_HPP
