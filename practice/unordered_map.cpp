#include <iostream>
#include <string>
#include <unordered_map>
using namespace std;

class User{
    private:
        string username;
        string password;
        int age;

    public:
        // Constructors
        User() {}
        User(string uname, string pword, int a)
            : username(uname), password(pword), age(a) {}

        // Getters
        string getUsername() const { return username; }
        string getPassword() const { return password; }
        int getAge() const { return age; }

        // Function to display user info
        void displayInfo() const
        {
            cout << "Username: " << username << ", Age: " << age << endl;
        }
};

// ---------------- MAIN PROGRAM ----------------
int main()
{
    // Create an unordered_map with key = username, value = User object
    unordered_map<string, User> users;

    // Add some users
    users["alice"] = User("alice", "pass123", 20);
    users["bob"] = User("bob", "hello123", 22);
    users["charlie"] = User("charlie", "qwerty", 19);

    // Search for a user
    string searchName;
    cout << "Enter username to search: ";
    cin >> searchName;

    // find() returns an iterator to the element or users.end() if not found
    auto it = users.find(searchName);

    if (it != users.end())
    {
        cout << "User found!\n";
        it->second.displayInfo();
    }
    else
    {
        cout << "User not found.\n";
    }

    // Display all users
    cout << "\n--- All Users ---\n";
    for (const auto &pair : users)
    {
        cout << pair.first << " -> ";
        pair.second.displayInfo();
    }

    return 0;
}
