#ifndef VIEW_COMMAND_HPP
#define VIEW_COMMAND_HPP

#include "Command.hpp"
#include "calendar/Calendar.hpp"
#include <vector>
#include <string>
#include <functional>

class ViewCommand : public Command {
private:
    Calendar& _calendar;
    bool _showAll;
    Date _startDate;
    Date _endDate;
    int _priorityFilter;
    bool _isPublicFilter;
    bool _isPrivateFilter;
    std::string _searchTerm;
    int _limit;
    bool _showPast;
    std::string _format;

    std::vector<Date> getOccurrencesInRange(const Event& event) const;
    std::vector<Event> getFilteredEvents() const;
    void printEvents(const std::vector<Event>& events) const;
    void printList(const std::vector<Event>& events) const;

public:
    ViewCommand(Calendar& calendar);
    ~ViewCommand() override = default;

    void initializeArguments() override;
    void validateArguments() override;
    void execute() override;
    void undo() override {};
    void redo() override {};
    std::string getName() const override { return "view"; }
    std::string getUniqueDescription() const override { return "view [options]"; };

    std::vector<char> serialize() const override { return {}; };
    void deserialize(const std::vector<char>& data, size_t offset) override {};
};

#endif // VIEW_COMMAND_HPP