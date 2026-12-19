#include "commands/Command.hpp" // Include the command interface
#include "calendar/Calendar.hpp" // Required for Calendar
#include "calendar/Event.hpp" // Required for Event
#include "calendar/Date.hpp"   // Required for Date
#include "calendar/RecurrenceRule.hpp" // Required for RecurrenceRule
#include "security/UserManager.hpp" // Required for UserManager

#include <iostream>
#include <string> // Required for std::string and std::getline
#include <memory> // Required for std::make_unique

int main() {
    // Create user manager to access saved user data
    UserManager userManager;
    
    // Check if there's a last logged in user
    Calendar* calendar;
    if (auto lastUser = userManager.getLastLoggedInUser()) {
        // Create calendar with last logged in user
        calendar = new Calendar(*lastUser);
        std::cout << "Welcome back, " << lastUser->getUsername();
        if (lastUser->getRole() == User::Role::ADMIN) {
            std::cout << " (Admin)";
        } else if (lastUser->getRole() == User::Role::GUEST) {
            std::cout << " (Guest)";
        }
        std::cout << std::endl;
    } else {
        // Create calendar with guest user
        std::cout << "Welcome, guest user!";
        std::cout << " Login with login <username>" << std::endl;
        calendar = new Calendar();
    }
    
    CommandLineInterface cli(*calendar); // Create a command line interface with the calendar

    std::string input;
    while (true) {
        std::cout << "> ";
        if (!std::getline(std::cin, input)) {
            std::cout << std::endl;
            break; // End of input (EOF / Ctrl+D)
        }

        if (input == "exit" || input == "quit") {
            break;
        }

        cli.processCommand(input);
    }

    // Clean up dynamically allocated calendar
    delete calendar;
    
    return 0;
}
