#include <iostream>
#include "nlohmann/json.hpp"
using json = nlohmann::json;

int main() {
    json user = {
        {"username", "JunMing"},
        {"status", "online"},
        {"messages", {"Hi!", "Welcome!"}}
    };

    std::cout << user.dump(4); // pretty print with 4 spaces
    return 0;
}
