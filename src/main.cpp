#include <iostream>
#include <string>
#include "../include/TodoManager.h"

using namespace std;

void showHelp()
{
    cout << "📝 Todo CLI - Usage:\n\n";
    cout << "Commands:\n";
    cout << "  todo add <desc> [priority] [date] [tags]  - Add a new todo\n";
    cout << "  todo list                                 - List all todos\n";
    cout << "  todo overdue                              - Show overdue tasks\n";
    cout << "  todo upcoming                             - Show upcoming tasks\n";
    cout << "  todo tag <tagname>                        - List todos by tag\n";
    cout << "  todo tags                                 - Show all tags\n";
    cout << "  todo done <id>                            - Mark as done\n";
    cout << "  todo delete <id>                          - Delete\n";
    cout << "  todo edit <id> <desc>                     - Edit\n";
    cout << "  todo search <keyword>                     - Search\n";
    cout << "  todo stats                                - Statistics\n";
    cout << "\nExamples:\n";
    cout << "  todo add \"Learn C++\" HIGH 2025-10-15 \"work,coding\"\n";
    cout << "  todo add \"Buy milk\" LOW 2025-10-08 \"personal,shopping\"\n";
    cout << "  todo tag work\n";
    cout << "  todo tags\n";
}

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        showHelp();
        return 1;
    }

    TodoManager manager;
    string command = argv[1];

    if (command == "add")
    {
        if (argc < 3)
        {
            cout << "❌ Error: Please provide a task description\n";
            cout << "Example: todo add \"Learn C++\" HIGH 2025-10-15 \"work,coding\"\n";
            return 1;
        }

        string description = argv[2];
        string priority = "MEDIUM";
        string dueDate = "";
        string tags = "";

        if (argc >= 4)
        {
            priority = argv[3];
            if (priority != "HIGH" && priority != "MEDIUM" && priority != "LOW")
            {
                cout << "❌ Invalid priority. Use: HIGH, MEDIUM, or LOW\n";
                return 1;
            }
        }

        if (argc >= 5)
        {
            dueDate = argv[4];
            if (dueDate.length() != 10 || dueDate[4] != '-' || dueDate[7] != '-')
            {
                cout << "❌ Invalid date format. Use: YYYY-MM-DD\n";
                return 1;
            }
        }

        if (argc >= 6)
        {
            tags = argv[5];
        }

        manager.add(description, priority, dueDate, tags);
    }
    else if (command == "list")
    {
        if (argc == 3)
        {
            // Filter by status: todo list DONE
            string status = argv[2];
            manager.listByStatus(status);
        }
        else
        {
            // List all
            manager.list();
        }
    }
    else if (command == "done")
    {
        if (argc < 3)
        {
            cout << "❌ Error: Please provide task ID\n";
            cout << "Example: todo done 1\n";
            return 1;
        }
        int id = stoi(argv[2]);
        manager.complete(id);
    }
    else if (command == "delete")
    {
        if (argc < 3)
        {
            cout << "❌ Error: Please provide task ID\n";
            cout << "Example: todo delete 1\n";
            return 1;
        }
        int id = stoi(argv[2]);
        manager.remove(id);
    }
    else if (command == "tag")
    {
        if (argc < 3)
        {
            cout << "❌ Error: Please provide a tag name\n";
            cout << "Example: todo tag work\n";
            return 1;
        }
        manager.listByTag(argv[2]);
    }
    else if (command == "tags")
    {
        manager.listAllTags();
    }
    else if (command == "search")
    {
        if (argc < 3)
        {
            cout << "❌ Error: Please provide a search keyword\n";
            cout << "Example: todo search \"bug\"\n";
            return 1;
        }
        manager.search(argv[2]);
    }
    else if (command == "edit")
    {
        if (argc < 4)
        {
            cout << "❌ Error: Please provide task ID and new description\n";
            cout << "Example: todo edit 1 \"Updated task description\"\n";
            return 1;
        }
        int id = stoi(argv[2]);
        manager.edit(id, argv[3]);
    }
    else if (command == "overdue")
    {
        manager.listOverdue();
    }
    else if (command == "upcoming")
    {
        manager.listUpcoming();
    }
    else if (command == "stats")
    {
        manager.stats();
    }
    else if (command == "help")
    {
        showHelp();
    }
    else
    {
        cout << "❌ Unknown command: " << command << "\n";
        showHelp();
        return 1;
    }

    return 0;
}
