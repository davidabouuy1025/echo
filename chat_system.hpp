#ifndef CHAT_SYSTEM_HPP
#define CHAT_SYSTEM_HPP

#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>
#include <ctime>
#include <fstream>
#include "include/nlohmann/json.hpp"

using json = nlohmann::json;
using namespace std;

// --- ENUMS ---

enum class MenuState
{
    MAIN_MENU,
    USER_MENU,
    FRIEND_REQUEST_MENU,
    CHAT_MENU
};

enum class UserStatus
{
    OFFLINE,
    ONLINE,
    BUSY
};

// --- STRUCTS ---

struct Message
{
    string sender;
    string receiver;
    string content;
    string timestamp;
};

// --- USER CLASS ---

class User
{
public:
    string username;
    string password;
    UserStatus status;
    vector<string> friends;
    vector<string> friendRequests;

    User() = default;
    User(string uname, string pword)
        : username(uname), password(pword), status(UserStatus::OFFLINE) {}

    bool checkPassword(const string &p) const
    {
        return p == password;
    }

    json toJson() const
    {
        return {
            {"username", username},
            {"password", password},
            {"status", static_cast<int>(status)},
            {"friends", friends},
            {"friendRequests", friendRequests}};
    }

    static User fromJson(const json &j)
    {
        User u;
        u.username = j.at("username");
        u.password = j.at("password");
        u.status = static_cast<UserStatus>(j.at("status"));
        u.friends = j.at("friends").get<vector<string>>();
        u.friendRequests = j.at("friendRequests").get<vector<string>>();
        return u;
    }
};

// --- CHAT CLASS ---

class Chat
{
public:
    string user1;
    string user2;
    Message *messages;   // allocated dynamically
    size_t msgCount;
    size_t msgCapacity;

    Chat(string u1 = "", string u2 = "")
        : user1(u1), user2(u2), msgCount(0), msgCapacity(5)
    {
        messages = (Message *)malloc(sizeof(Message) * msgCapacity);
    }

    ~Chat()
    {
        free(messages);
    }

    void addMessage(const string &sender, const string &receiver, const string &content)
    {
        if (msgCount >= msgCapacity)
        {
            msgCapacity *= 2;
            messages = (Message *)realloc(messages, sizeof(Message) * msgCapacity);
        }

        Message &msg = messages[msgCount++];
        msg.sender = sender;
        msg.receiver = receiver;
        msg.content = content;
        msg.timestamp = currentTime();
    }

    void displayChat(const string &viewer) const
    {
        cout << "--- Chat with "
             << (viewer == user1 ? user2 : user1) << " ---\n";
        for (size_t i = 0; i < msgCount; i++)
        {
            const Message &msg = messages[i];
            cout << "[" << msg.timestamp << "] "
                 << msg.sender << ": " << msg.content << "\n";
        }
    }

    json toJson() const
    {
        json arr = json::array();
        for (size_t i = 0; i < msgCount; i++)
        {
            const Message &m = messages[i];
            arr.push_back({{"sender", m.sender},
                           {"receiver", m.receiver},
                           {"content", m.content},
                           {"timestamp", m.timestamp}});
        }
        return {
            {"user1", user1},
            {"user2", user2},
            {"messages", arr}};
    }

    static Chat *fromJson(const json &j)
    {
        Chat *c = new Chat(j.at("user1"), j.at("user2"));
        for (const auto &mj : j.at("messages"))
        {
            c->addMessage(mj.at("sender"), mj.at("receiver"), mj.at("content"));
        }
        return c;
    }

private:
    static string currentTime()
    {
        time_t now = time(nullptr);
        char buf[20];
        strftime(buf, sizeof(buf), "%H:%M:%S", localtime(&now));
        return string(buf);
    }
};

// --- CHAT SYSTEM CLASS ---

class ChatSystem
{
public:
    unordered_map<string, User *> users;
    vector<Chat *> chats;
    User *currentUser = nullptr;

    ChatSystem()
    {
        cout << "[System] Initialized.\n";
    }

    ~ChatSystem()
    {
        for (auto &p : users)
            delete p.second;
        for (auto c : chats)
            delete c;
        cout << "[System] Memory released.\n";
    }

    void registerUser()
    {
        string uname, pword;
        cout << "Enter new username: ";
        cin >> uname;

        if (users.find(uname) != users.end())
        {
            cout << "Username already exists.\n";
            return;
        }

        cout << "Enter password: ";
        cin >> pword;

        User *newUser = new User(uname, pword);
        users[uname] = newUser;

        saveData();
        cout << "Registration successful.\n";
    }

    void login()
    {
        string uname, pword;
        cout << "Username: ";
        cin >> uname;
        cout << "Password: ";
        cin >> pword;

        auto it = users.find(uname);
        if (it == users.end() || !it->second->checkPassword(pword))
        {
            cout << "Invalid credentials.\n";
            return;
        }

        currentUser = it->second;
        currentUser->status = UserStatus::ONLINE;
        cout << "Welcome, " << currentUser->username << "!\n";
    }

    void logout()
    {
        if (currentUser)
        {
            currentUser->status = UserStatus::OFFLINE;
            currentUser = nullptr;
        }
    }

    void addFriend()
    {
        if (!currentUser)
            return;

        string target;
        cout << "Enter friend's username: ";
        cin >> target;

        if (users.find(target) == users.end())
        {
            cout << "User not found.\n";
            return;
        }
        if (target == currentUser->username)
        {
            cout << "You cannot add yourself.\n";
            return;
        }

        users[target]->friendRequests.push_back(currentUser->username);
        saveData();
        cout << "Friend request sent.\n";
    }

    void viewFriendRequests()
    {
        if (!currentUser)
            return;

        auto &reqs = currentUser->friendRequests;
        if (reqs.empty())
        {
            cout << "No friend requests.\n";
            return;
        }

        cout << "--- Friend Requests ---\n";
        for (size_t i = 0; i < reqs.size(); i++)
            cout << i + 1 << ". " << reqs[i] << endl;

        int choice;
        char action;
        cout << "Select request number: ";
        cin >> choice;
        cout << "Action (A/R): ";
        cin >> action;

        string fromUser = reqs[choice - 1];
        if (action == 'A' || action == 'a')
        {
            currentUser->friends.push_back(fromUser);
            users[fromUser]->friends.push_back(currentUser->username);
            cout << "Friend added.\n";
        }
        reqs.erase(reqs.begin() + (choice - 1));
        saveData();
    }

    void openChat()
    {
        if (!currentUser)
            return;

        string friendName;
        cout << "Enter friend's username to chat: ";
        cin >> friendName;

        if (!isFriend(friendName))
        {
            cout << "Not your friend.\n";
            return;
        }

        Chat *chat = getChat(currentUser->username, friendName);
        chat->displayChat(currentUser->username);

        string msg;
        cout << "Type message ('/exit' to stop):\n";
        cin.ignore();
        while (true)
        {
            cout << "> ";
            getline(cin, msg);
            if (msg == "/exit")
                break;
            chat->addMessage(currentUser->username, friendName, msg);
        }
        saveData();
    }

    void saveData()
    {
        json j;

        // --- Save Users as array ---
        j["users"] = json::array();
        for (auto &p : users)
            j["users"].push_back(p.second->toJson());

        // --- Save Chats ---
        j["chats"] = json::array();
        for (auto &c : chats)
            j["chats"].push_back(c->toJson());

        ofstream file("data.json", ios::out | ios::trunc);
        if (!file.is_open())
        {
            cerr << "Failed to open data.json for writing!\n";
            return;
        }

        file << setw(4) << j;
        file.close();

        cout << "✅ Data saved to data.json (" << users.size() << " users)\n";
    }

    void loadData()
    {
        ifstream file("data.json");
        if (!file.is_open())
        {
            cout << "No previous data found!\n";
            return;
        }

        json j;
        file >> j;
        file.close();

        // --- Load Users ---
        for (auto &el : j["users"].items()) {
            string uname = el.key();
            string pass = el.value()["password"];
            User *user = new User(uname, pass);
            users[uname] = user;
        }

        cout << "✅ Loaded " << users.size() << " users from data.json\n";
    }

private:
    bool isFriend(const string &fname)
    {
        return find(currentUser->friends.begin(),
                    currentUser->friends.end(),
                    fname) != currentUser->friends.end();
    }

    Chat *getChat(const string &u1, const string &u2)
    {
        for (auto c : chats)
        {
            if ((c->user1 == u1 && c->user2 == u2) ||
                (c->user1 == u2 && c->user2 == u1))
                return c;
        }
        Chat *newChat = new Chat(u1, u2);
        chats.push_back(newChat);
        return newChat;
    }
};

#endif
