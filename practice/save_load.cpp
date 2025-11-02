#include <iostream>
#include <fstream>         // for file I/O
#include "nlohmann/json.hpp"
using json = nlohmann::json;
using namespace std;

int main() {
    // Create a JSON object
    json user;
    user["username"] = "junming";
    user["age"] = 21;
    user["skills"] = {"C++", "Python", "Networking"};

    // Open file for writing
    ofstream file("data.json");
    if (!file.is_open()) {
        cerr << "Failed to open file for writing\n";
        return 1;
    }

    // Write JSON (pretty format)
    file << user.dump(4);  // 4 = indentation
    file.close();

    cout << "✅ Data saved to data.json\n";
}
