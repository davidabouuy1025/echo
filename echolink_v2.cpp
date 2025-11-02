#include <stdlib.h>
#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <fstream>
#include <iomanip>
#include "include/nlohmann/json.hpp"

using json = nlohmann::json;
using namespace std;

// Structs and Enums
struct MessageContent
{
    string content;       // store message
    MessageContent *next; // points to the next message
};

struct Message
{
    string sender;
    string receiver;
    MessageContent *content_start;
    MessageContent *content_end;
};

enum class MenuState
{
    MAIN_MENU,
    USER_MENU,
    CHAT_MENU
};

// Message Handling
Message *create_new_chat(const string &sender, const string &receiver)
{
    // new to allocate memory
    Message *chat = new Message;
    chat->sender = sender;
    chat->receiver = receiver;
    chat->content_start = nullptr;
    chat->content_end = nullptr;
    return chat;
}

void create_new_msg(Message *chat, const string &content)
{
    // new to allocate memory
    MessageContent *msg = new MessageContent;
    msg->content = content;
    msg->next = nullptr;

    if (chat->content_start == nullptr)
    {
        chat->content_start = msg;
        chat->content_end = msg;
    }
    else
    {
        chat->content_end->next = msg;
        chat->content_end = msg;
    }
}

// User Class
class User
{
public:
    string username;
    string password;
    vector<string> friends;
    vector<string> friend_requests;

    // map friend username to Message* (linked list of messages)
    unordered_map<string, Message *> chat_map;

    User() = default;
    User(string uname, string pword) : username(uname), password(pword) {}

    bool checkPassword(const string &p) { return p == password; }

    json toJson() const
    {
        return {
            {"username", username},
            {"password", password},
            {"friends", friends},
            {"friend_requests", friend_requests}};
    }

    static User fromJson(const json &j)
    {
        User u;
        u.username = j.at("username").get<string>();
        u.password = j.at("password").get<string>();
        if (j.contains("friends"))
            u.friends = j.at("friends").get<vector<string>>();
        if (j.contains("friend_requests"))
            u.friend_requests = j.at("friend_requests").get<vector<string>>();
        return u;
    }
};

// Chat System Class
class ChatSystem
{
public:
    unordered_map<string, User> users;
    User *current_user = nullptr;

    ChatSystem()
    {
        cout << "[System] Initialized\n";
        loadData();
    }

    // Register user
    void registerUser()
    {
        string uname, pword;
        cout << "Enter new username: ";
        cin >> uname;

        if (users.find(uname) != users.end())
        {
            cout << "[Error] Username already exists.\n";
            return;
        }

        cout << "Enter password: ";
        cin >> pword;

        users[uname] = User(uname, pword);
        saveData();
        cout << "[System] Registration successful!\n";
    }

    // Login
    void login()
    {
        string uname, pword;
        cout << "Username: ";
        cin >> uname;
        cout << "Password: ";
        cin >> pword;

        if (users.find(uname) == users.end())
        {
            cout << "[Error] User not found.\n";
            return;
        }

        if (!users[uname].checkPassword(pword))
        {
            cout << "[Error] Incorrect password.\n";
            return;
        }

        current_user = &users[uname];
        cout << "[System] Welcome back, " << uname << "!\n";
    }

    // Add friend
    void addFriend()
    {
        string fname;
        cout << "Enter friend's username: ";
        cin >> fname;

        if (users.find(fname) == users.end())
        {
            cout << "'" << fname << "' is not found!" << endl;
            return;
        }

        if (fname == current_user->username)
        {
            cout << "[System] You cannot add yourself." << endl;
            return;
        }

        for (auto &request : users[fname].friend_requests)
        {
            if (request == current_user->username)
            {
                cout << "[System] You have already sent a request to " << fname << ".\n";
                return;
            }
        }

        for (int k = 0; k < current_user->friend_requests.size(); k++)
        {
            if (current_user->friend_requests[k] == fname)
            {
                current_user->friend_requests.erase(current_user->friend_requests.begin() + k);
                current_user->friends.push_back(fname);
                users[fname].friends.push_back(current_user->username);
                saveData();
                return;
            }
        }

        users[fname].friend_requests.push_back(current_user->username);
        cout << "[System] Friend request sent to " << fname << "\n";
        saveData();
    }

    // View Friend Requests
    void viewRequest()
    {
        if (!current_user)
            return;

        auto &requests = current_user->friend_requests;
        if (requests.empty())
        {
            cout << "[System] No pending friend requests.\n";
            return;
        }

        cout << "\n--- Friend Requests ---\n";
        for (int i = 0; i < requests.size(); i++)
            cout << i + 1 << ". " << requests[i] << " [A]ccept / [R]eject\n";

        cout << "\nEnter friend ID (0 to exit): ";
        int friend_id;
        cin >> friend_id;
        if (friend_id == 0)
            return;

        if (friend_id < 1 || friend_id > requests.size())
        {
            cout << "[Error] Invalid friend ID.\n";
            return;
        }

        string opr;
        cout << "[A / R]: ";
        cin >> opr;

        string friend_uname = requests[friend_id - 1];
        if (opr == "A" || opr == "a")
        {
            users[friend_uname].friends.push_back(current_user->username);
            current_user->friends.push_back(friend_uname);
            cout << "\n[System] " << current_user->username << " is now friends with " << friend_uname << "\n";
        }
        else
        {
            cout << "[System] You rejected the friend request from " << friend_uname << "\n";
        }
        requests.erase(requests.begin() + (friend_id - 1));
        saveData();
    }

    // Unfriend
    void changeStatus()
    {
        if (!current_user)
            return;

        auto &friend_list = current_user->friends;
        if (friend_list.empty())
        {
            cout << "[System] No friends yet.\n";
            return;
        }

        cout << "\n--- Friends ---\n";
        for (int i = 0; i < friend_list.size(); i++)
            cout << i + 1 << ". " << friend_list[i] << "\n";

        cout << "\nEnter friend ID to unfriend (0 to exit): ";
        int friend_id;
        cin >> friend_id;

        if (friend_id == 0)
        {
            cout << "[System] Cancelled.\n";
            return;
        }

        if (friend_id < 1 || friend_id > friend_list.size())
        {
            cout << "[Error] Invalid friend ID.\n";
            return;
        }

        string dlt_friend = friend_list[friend_id - 1];
        cout << "Confirm unfriend " << dlt_friend << "? [Y/N]: ";
        string confirm;
        cin >> confirm;

        if (confirm != "Y" && confirm != "y")
        {
            cout << "[System] Cancelled.\n";
            return;
        }

        User &friend_user = users[dlt_friend];
        friend_user.friends.erase(
            remove(friend_user.friends.begin(), friend_user.friends.end(), current_user->username),
            friend_user.friends.end());
        current_user->friends.erase(current_user->friends.begin() + (friend_id - 1));

        saveData();
        cout << "[System] You have unfriended " << dlt_friend << ".\n";
    }

    // Display friends (returns friend username or "q" / "-1")
    string displayFriend()
    {
        if (current_user->friends.empty())
        {
            cout << "[System] You have no friends yet.\n";
            return "q";
        }

        cout << "\n--- Friends ---\n";
        for (int i = 0; i < current_user->friends.size(); i++)
            cout << i + 1 << ". " << current_user->friends[i] << "\n";

        cout << "Who would you like to chat with? (0 to cancel): ";
        int friend_id;
        cin >> friend_id;

        if (friend_id == 0)
            return "q";
        if (friend_id < 1 || friend_id > current_user->friends.size())
            return "-1";
        return current_user->friends[friend_id - 1];
    }

    Message *getOrCreateChat(User &u1, User &u2)
    {
        if (u1.chat_map.count(u2.username))
            return u1.chat_map[u2.username]; // Chat already exists

        // Create new shared chat
        Message *chat = create_new_chat(u1.username, u2.username);
        u1.chat_map[u2.username] = chat;
        u2.chat_map[u1.username] = chat;
        return chat;
    }

    // Start chat
    void startChat(const string &friend_username)
    {
        User &friend_user = users[friend_username];
        Message *chat = getOrCreateChat(*current_user, friend_user);

        // Show previous messages
        cout << "\n--- Chat History ---\n";
        MessageContent *curr = chat->content_start;
        while (curr != nullptr)
        {
            cout << curr->content << endl;
            curr = curr->next;
        }

        cout << "\n[Chat started with " << friend_username << "]\n";
        cout << "(Type 'exit' to end chat)\n";

        string msg;
        while (true)
        {
            cout << "> ";
            getline(cin >> ws, msg);
            if (msg == "exit")
                break;

            string formatted = "[" + current_user->username + "]: " + msg;
            create_new_msg(chat, formatted);
            cout << formatted << endl;
        }

        cout << "[System] Chat ended.\n";
    }

    // Show all users
    void showAllUsers()
    {
        if (users.empty())
        {
            cout << "No users registered.\n";
            return;
        }

        cout << "\n--- All Users ---\n";
        for (const auto &pair : users)
            cout << "- " << pair.first << "\n";
    }

    // Save and Load
    void saveData()
    {
        json j;
        j["users"] = json::array();

        for (auto &p : users)
            j["users"].push_back(p.second.toJson());

        ofstream file("data.json");
        file << setw(4) << j;
        cout << "[System] Data saved (" << users.size() << " users)\n";
    }

    void loadData()
    {
        ifstream file("data.json");
        if (!file.is_open())
        {
            cout << "[System] No previous data found.\n";
            return;
        }

        file.seekg(0, ios::end);
        if (file.tellg() == 0)
        {
            cout << "[System] data.json is empty.\n";
            file.close();
            return;
        }
        file.seekg(0, ios::beg);

        json j;
        try
        {
            file >> j;
        }
        catch (const json::parse_error &e)
        {
            cout << "[Error] JSON parse failed: " << e.what() << "\n";
            return;
        }

        users.clear();
        if (j.contains("users"))
        {
            for (const auto &u : j["users"])
            {
                User user = User::fromJson(u);
                users[user.username] = user;
            }
        }

        cout << "[System] Loaded " << users.size() << " users.\n";
    }

    // Logout
    void logout()
    {
        if (current_user)
        {
            cout << "[System] Logged out: " << current_user->username << "\n";
            current_user = nullptr;
        }
    }

    ~ChatSystem()
    {
        unordered_set<Message *> freed;

        for (auto &[uname, user] : users)
        {
            for (auto &[fname, chat] : user.chat_map)
            {
                if (!freed.count(chat))
                {
                    // Free message linked list
                    MessageContent *curr = chat->content_start;
                    while (curr)
                    {
                        MessageContent *next = curr->next;
                        delete curr;
                        curr = next;
                    }
                    delete chat;
                    freed.insert(chat);
                }
            }
        }
    }
};

// Main Function
int main()
{
    ChatSystem system;
    MenuState menu = MenuState::MAIN_MENU;
    int choice;
    bool running = true;
    string chat_option;

    while (running)
    {
        if (menu == MenuState::MAIN_MENU)
        {
            cout << "\n=== EchoLink ===\n";
            cout << "1 - Register\n";
            cout << "2 - Login\n";
            cout << "3 - Show All Users\n";
            cout << "4 - Exit\n> ";
            cin >> choice;

            switch (choice)
            {
            case 1:
                system.registerUser();
                break;

            case 2:
                system.login();
                if (system.current_user)
                {
                    menu = MenuState::USER_MENU;
                    cout << "[System] Successfully signed in!\n";
                }
                break;

            case 3:
                system.showAllUsers();
                break;

            case 4:
                running = false;
                break;

            default:
                cout << "Invalid option.\n";
                break;
            }
        }

        else if (menu == MenuState::USER_MENU && system.current_user)
        {
            cout << "\n--- Welcome, " << system.current_user->username << " ---\n";
            cout << "1 - Add Friends\n";
            cout << "2 - View Friend Requests\n";
            cout << "3 - View Friends/ Change Status\n";
            cout << "4 - Open Chat\n";
            cout << "9 - Logout\n> ";
            cin >> choice;

            switch (choice)
            {
            case 1:
                system.addFriend();
                break;

            case 2:
                system.viewRequest();
                break;

            case 3:
                system.changeStatus();
                break;

            case 4:
                menu = MenuState::CHAT_MENU;
                break;

            case 9:
                system.logout();
                menu = MenuState::MAIN_MENU;
                break;

            default:
                cout << "Invalid choice.\n";
                break;
            }
        }

        else if (menu == MenuState::CHAT_MENU && system.current_user)
        {
            chat_option = system.displayFriend();

            if (chat_option == "q")
            {
                cout << "[System] Returning to user menu...\n";
                menu = MenuState::USER_MENU;
            }
            else if (chat_option == "-1")
            {
                cout << "Invalid Input\n";
            }
            else
            {
                system.startChat(chat_option);
                menu = MenuState::USER_MENU;
            }
        }
    }

    cout << "[System] Exiting program...\n";
    return 0;
}
