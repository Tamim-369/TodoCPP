#include <iostream>
#include <string>
#include "../include/TodoManager.h"
#ifdef _WIN32
#include <io.h>
#define ISATTY _isatty
#define STDOUT_FILENO _fileno(stdout)
#else
#include <unistd.h>
#define ISATTY isatty
#endif
using namespace std;
bool useColor = isatty(STDOUT_FILENO);
const string RESET = useColor ? "\033[0m" : "";
const string BOLD = useColor ? "\033[1m" : "";
const string GREEN = useColor ? "\033[32m" : "";
const string CYAN = useColor ? "\033[36m" : "";
const string GRAY = useColor ? "\033[90m" : "";
const string RED = useColor ? "\033[31m" : "";

void showHelp()
{
    bool useColor = ISATTY(STDOUT_FILENO);
    string RESET = useColor ? "\033[0m" : "";
    string BOLD = useColor ? "\033[1m" : "";
    string GREEN = useColor ? "\033[32m" : "";
    string CYAN = useColor ? "\033[36m" : "";
    string GRAY = useColor ? "\033[90m" : "";
    string RED = useColor ? "\033[31m" : "";

    cout << BOLD << "📝 Todo CLI" << RESET << " — A simple, powerful task manager\n\n";

    cout << BOLD << "USAGE:" << RESET << "\n";
    cout << "  todo <command> [arguments]\n\n";

    cout << BOLD << "COMMANDS:" << RESET << "\n";
    cout << "  " << GREEN << "add" << RESET << " <desc> [priority] [date] [tags]   " << GRAY << "• Add a new todo" << RESET << "\n";
    cout << "  " << GREEN << "list" << RESET << "                                  " << GRAY << "• Pick & edit interactively (with fzf)" << RESET << "\n";
    cout << "  " << GREEN << "ls" << RESET << "                                    " << GRAY << "• Show plain list (like Unix ls)" << RESET << "\n";
    cout << "  " << GREEN << "overdue" << RESET << "                               " << GRAY << "• Show overdue tasks" << RESET << "\n";
    cout << "  " << GREEN << "upcoming" << RESET << "                              " << GRAY << "• Show next 7 days" << RESET << "\n";
    cout << "  " << GREEN << "tag" << RESET << " <tagname>                        " << GRAY << "• Filter by tag" << RESET << "\n";
    cout << "  " << GREEN << "tags" << RESET << "                                  " << GRAY << "• List all tags" << RESET << "\n";
    cout << "  " << GREEN << "done" << RESET << " <id>                             " << GRAY << "• Mark as completed" << RESET << "\n";
    cout << "  " << GREEN << "delete" << RESET << " <id>                           " << GRAY << "• Remove a todo" << RESET << "\n";
    cout << "  " << GREEN << "edit" << RESET << " <id> <desc> [priority] [date] [tags] " << GRAY << "• Full edit" << RESET << "\n";
    cout << "  " << GREEN << "search" << RESET << " <keyword>                      " << GRAY << "• Find by keyword" << RESET << "\n";
    cout << "  " << GREEN << "stats" << RESET << "                                 " << GRAY << "• Show statistics" << RESET << "\n";
    cout << "  " << GREEN << "help" << RESET << "                                  " << GRAY << "• Show this help" << RESET << "\n\n";

    cout << BOLD << "EXAMPLES:" << RESET << "\n";
    cout << "  " << CYAN << "todo add \"Learn C++\" HIGH 2025-10-15 \"work,coding\"" << RESET << "\n";
    cout << "  " << CYAN << "todo list                " << GRAY << " # pick & edit" << RESET << "\n";
    cout << "  " << CYAN << "todo ls                  " << GRAY << " # plain list" << RESET << "\n";
    cout << "  " << CYAN << "todo ls DONE             " << GRAY << " # show completed" << RESET << "\n";
    cout << "  " << CYAN << "todo tag work" << RESET << "\n\n";

    cout << GRAY << "💡 Priority: HIGH | MEDIUM | LOW  •  Date format: YYYY-MM-DD" << RESET << "\n";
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
    else if (command == "ls")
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
            manager.ls();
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

    else if (command == "list")
    {
        manager.interactivePick();
    }

    else if (command == "edit")
    {
        if (argc < 4)
        {
            cout << "❌ Error: Please provide task ID and new description\n";
            cout << "Usage: todo edit <id> <description> [priority] [due_date] [tags]\n";
            cout << "Example: todo edit 1 \"Fix config\" HIGH 2025-10-20 \"neovim,config\"\n";
            return 1;
        }

        try
        {
            int id = stoi(argv[2]);
            if (id <= 0)
                throw std::invalid_argument("");

            string desc = argv[3];
            string priority = (argc > 4) ? argv[4] : "";
            string dueDate = (argc > 5) ? argv[5] : "";
            string tags = (argc > 6) ? argv[6] : "";

            manager.edit(id, desc, priority, dueDate, tags);
        }
        catch (const std::exception &e)
        {
            cerr << RED << "❌ Error: Invalid task ID. Must be a positive number.\n"
                 << RESET;
            cerr << "Example: todo edit 1 \"New description\" HIGH 2025-12-01 \"work,urgent\"\n";
            return 1;
        }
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
    else if (command == "--help")
    {
        showHelp();
    }
    else if (command == "-h")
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
