#include "net-platform.h"
#include <iostream>
#include "string_helpers.h"

bool test_resolve_hostname(std::string name) {
    Address a = Address {};
    bool success = resolve(name, 10, a);
    std::cout << a.to_string() << std::endl;
    return success;
}