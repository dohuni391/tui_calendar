#ifndef EDITCOMMAND_HPP
#define EDITCOMMAND_HPP

#include "commands/Command.hpp"
#include "calendar/Calendar.hpp"
#include "calendar/Event.hpp"

class EditCommand : public Command {
private:
    Calendar& _calendar;
    Event _originalEvent;
    Event _editedEvent;
    bool _hasDateRange = false;
    std::pair<Date, Date> _dateRange;
    std::string _title;
    bool _edited = false;

    std::vector<Date> getOccurrencesInRange(const Event& event) const;
    std::vector<Event> getMatchingEvents() const;

public:
    EditCommand(Calendar& calendar);
    void initializeArguments() override;
    void validateArguments() override;
    void execute() override;
    void undo() override;
    void redo() override;
    std::string getName() const override { return "edit"; }
    std::string getUniqueDescription() const override { return "Edit an existing event."; }
    std::vector<char> serialize() const override;
    void deserialize(const std::vector<char>& data, size_t offset) override;
};

#endif // EDITCOMMAND_HPP
