#include "calendar/Date.hpp"
#include <cassert>
#include <iostream>

int main() {
    Date date(2025, 5, 20);
    assert(date.getYear() == 2025);
    assert(date.getMonth() == 5);
    assert(date.getDay() == 20);
    assert(Date(2024, 2, 29).isValid());
    assert(!Date(2025, 2, 29).isValid());
    std::cout << "date tests passed\n";
    return 0;
}
