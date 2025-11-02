#include "chat_system.hpp"

int main()
{
    // --- Initialize System ---
    ChatSystem *system = new ChatSystem();
    system->loadData();

    MenuState menu = MenuState::MAIN_MENU;
    int choice;
    bool running = true;

    // --- Show loaded users ---
    cout << "\n--- All Users ---\n";
    if (system->users.empty())
    {
        cout << "No users found.\n";
    }
    else
    {
        for (const auto &pair : system->users)
            cout << "- " << pair.first << "\n";
    }

    // --- Main Menu Loop ---
    while (running)
    {
        if (menu == MenuState::MAIN_MENU)
        {
            cout << "\n--- EchoLink ---\n";
            cout << "Welcome to EchoLink, the offline chat simulator.\n";
            cout << "1 - Register\n";
            cout << "2 - Login\n";
            cout << "3 - Exit\n> ";
            cin >> choice;

            switch (choice)
            {
            case 1:
                system->registerUser();
                break;

            case 2:
                system->login();
                if (system->currentUser)
                    menu = MenuState::USER_MENU;
                break;

            case 3:
                running = false;
                break;

            default:
                cout << "Invalid option.\n";
                break;
            }
            
            system->saveData();
        }

        // --- USER MENU ---
        if (menu == MenuState::USER_MENU && system->currentUser)
        {
            bool userMenuRunning = true;

            while (userMenuRunning)
            {
                cout << "\n--- EchoLink ---\n";
                cout << "Welcome back, " << system->currentUser->username << "!\n";
                cout << "1 - View Friends\n";
                cout << "2 - Add Friend\n";
                cout << "3 - View Friend Requests\n";
                cout << "4 - Open Chat\n";
                cout << "5 - Logout\n> ";
                cin >> choice;

                switch (choice)
                {
                case 1:
                    if (system->currentUser->friends.empty())
                    {
                        cout << "No friends found.\n";
                    }
                    else
                    {
                        cout << "--- Friends ---\n";
                        for (const auto &f : system->currentUser->friends)
                            cout << "- " << f << "\n";
                    }
                    break;

                case 2:
                    system->addFriend();
                    break;

                case 3:
                    system->viewFriendRequests();
                    break;

                case 4:
                    system->openChat();
                    break;

                case 5:
                    system->logout();
                    menu = MenuState::MAIN_MENU;
                    userMenuRunning = false;
                    break;

                default:
                    cout << "Invalid option.\n";
                    break;
                }
            }
        }
    }

    delete system; // free memory
    return 0;
}
