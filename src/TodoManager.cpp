#include "../include/TodoManager.h"
#include <iostream>
#include <fstream>
#include <algorithm>
#include <ctime>
#include <sstream>
#include <iomanip>
#include <set>
#include <cstdlib>
#include <sys/stat.h>
#include <cerrno>
#ifdef _WIN32
#include <windows.h> // For terminal width (Windows)
#else
#include <sys/ioctl.h> // For terminal width (Unix-like)
#include <unistd.h>
#endif

using namespace std;

// Helper function to get home directory
std::string getHomeDirectory()
{
    const char *home = std::getenv("HOME");
    return home ? std::string(home) : ".";
}

// Helper function to create directory
bool createDirectory(const std::string &path)
{
    struct stat info;

    // Check if directory exists
    if (stat(path.c_str(), &info) == 0 && S_ISDIR(info.st_mode))
    {
        return true; // Already exists
    }

    // Create directory
    return mkdir(path.c_str(), 0755) == 0 || errno == EEXIST;
}

// Helper function to get terminal width
int getTerminalWidth()
{
#ifdef _WIN32
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &csbi))
        return csbi.srWindow.Right - csbi.srWindow.Left + 1;
    return 80; // Fallback
#else
    struct winsize w;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == 0)
        return w.ws_col;
    return 80; // Fallback
#endif
}

// Constructor - default filename
TodoManager::TodoManager()
{
    std::string homeDir = getHomeDirectory();
    std::string configDir = homeDir + "/.todocpp";

    // Create config directory if it doesn't exist
    if (!createDirectory(configDir))
    {
        std::cerr << "Warning: Could not create config directory. Using current directory.\n";
        filename = "todos.json";
    }
    else
    {
        filename = configDir + "/todos.json";
    }

    load();
}

// Constructor - custom filename
TodoManager::TodoManager(const string &file) : filename(file)
{
    load();
}

// Helper function to get current date in YYYY-MM-DD format
string getCurrentDate()
{
    time_t now = time(0);
    tm *ltm = localtime(&now);
    stringstream ss;
    ss << (1900 + ltm->tm_year) << "-"
       << setfill('0') << setw(2) << (1 + ltm->tm_mon) << "-"
       << setfill('0') << setw(2) << ltm->tm_mday;
    return ss.str();
}

// Helper function to compare dates (returns true if date1 < date2)
bool isDateBefore(const string &date1, const string &date2)
{
    return date1 < date2; // Works because format is YYYY-MM-DD
}

// Load todos from file
void TodoManager::load()
{
    ifstream file(filename);
    if (file.is_open())
    {
        try
        {
            file >> todos;
            if (!todos.is_array())
            {
                todos = json::array();
            }
        }
        catch (...)
        {
            todos = json::array();
        }
        file.close();
    }
    else
    {
        todos = json::array();
    }
}

// Save todos to file
void TodoManager::save()
{
    ofstream file(filename);
    if (!file)
    {
        cerr << "Error: Cannot save to file!\n";
        return;
    }
    file << todos.dump(4);
    file.close();
}

// Add a new todo
void TodoManager::add(const string &description, const string &priority,
                      const string &dueDate, const string &tags)
{
    json todo;
    todo["id"] = todos.size() + 1;
    todo["description"] = description;
    todo["status"] = "IN_PROGRESS";
    todo["priority"] = priority;
    todo["created_at"] = getCurrentDate();

    if (!dueDate.empty())
    {
        todo["due_date"] = dueDate;
    }

    if (!tags.empty())
    {
        // Split tags by comma
        json tagArray = json::array();
        stringstream ss(tags);
        string tag;
        while (getline(ss, tag, ','))
        {
            // Trim whitespace
            tag.erase(0, tag.find_first_not_of(" \t"));
            tag.erase(tag.find_last_not_of(" \t") + 1);
            if (!tag.empty())
            {
                tagArray.push_back(tag);
            }
        }
        todo["tags"] = tagArray;
    }

    todos.push_back(todo);
    save();

    string priorityIcon = (priority == "HIGH") ? "🔴" : (priority == "MEDIUM") ? "🟠"
                                                                               : "🟡";

    cout << "[+] Todo added! (ID: " << todo["id"]
         << ", Priority: " << priorityIcon << " " << priority;

    if (!dueDate.empty())
    {
        cout << ", Due: " << dueDate;
    }

    if (!tags.empty())
    {
        cout << ", Tags: " << tags;
    }

    cout << ")\n";
}

// List all todos
void TodoManager::list()
{
    if (todos.empty())
    {
        cout << "No todos yet. Add one with: todo add \"your task\"\n";
        return;
    }

    string today = getCurrentDate();
    int termWidth = getTerminalWidth();
    termWidth = max(80, min(termWidth, 120)); // Constrain width for readability

    // Define column widths dynamically based on terminal width
    int idWidth = 10;                                                                              // Fixed for ID
    int statusWidth = 12;                                                                          // For ✅ or ⏳
    int priorityWidth = 10;                                                                        // For 🔴, 🟠, 🟡
    int dueDateWidth = 13;                                                                         // For Due Date + optional (!)
    int minDescWidth = 20;                                                                         // Minimum description width
    int minTagsWidth = 15;                                                                         // Minimum tags width
    int totalFixedWidth = idWidth + statusWidth + priorityWidth + dueDateWidth + minTagsWidth + 7; // Borders + padding
    int availableWidth = termWidth - totalFixedWidth;
    int descWidth = max(minDescWidth, availableWidth / 2);         // Allocate half of remaining space to description
    int tagsWidth = max(minTagsWidth, availableWidth - descWidth); // Rest to tags

    // Adjust if total exceeds terminal width
    int totalWidth = idWidth + statusWidth + priorityWidth + descWidth + dueDateWidth + tagsWidth + 7;
    if (totalWidth > termWidth)
    {
        int excess = totalWidth - termWidth;
        if (descWidth > minDescWidth)
            descWidth -= excess / 2;
        if (tagsWidth > minTagsWidth)
            tagsWidth -= excess - (excess / 2);
    }

    // Print table header
    cout << "\nYour Todos:\n";
    cout << "+" << string(idWidth, '-') << "+" << string(statusWidth, '-') << "+"
         << string(priorityWidth, '-') << "+" << string(descWidth, '-') << "+"
         << string(dueDateWidth, '-') << "+" << string(tagsWidth, '-') << "+\n";

    cout << "| " << left << setw(idWidth) << "ID" << "| "
         << setw(statusWidth) << "Status" << "| "
         << setw(priorityWidth) << "Priority" << "| "
         << setw(descWidth) << "Description" << "| "
         << setw(dueDateWidth) << "Due Date" << "| "
         << setw(tagsWidth) << "Tags" << "|\n";

    cout << "+" << string(idWidth, '-') << "+" << string(statusWidth, '-') << "+"
         << string(priorityWidth, '-') << "+" << string(descWidth, '-') << "+"
         << string(dueDateWidth, '-') << "+" << string(tagsWidth, '-') << "+\n";

    // Print table rows
    for (const auto &todo : todos)
    {
        string status = todo["status"].get<string>();
        string priority = todo.value("priority", "MEDIUM");
        string dueDate = todo.value("due_date", "");
        string description = todo["description"].get<string>();
        string statusIcon = (status == "DONE") ? "✅" : "⏳";
        string priorityIcon = (priority == "HIGH") ? "🔴" : (priority == "MEDIUM") ? "🟠"
                                                                                   : "🟡";

        // Truncate description if too long
        if (description.length() > static_cast<size_t>(descWidth - 4))
        {
            description = description.substr(0, descWidth - 7) + "...";
        }

        // Format due date with overdue indicator
        string dueDateStr = dueDate;
        if (!dueDate.empty() && status != "DONE" && isDateBefore(dueDate, today))
        {
            dueDateStr += " (!)";
            if (dueDateStr.length() > static_cast<size_t>(dueDateWidth - 3))
            {
                dueDateStr = dueDate.substr(0, dueDateWidth - 6) + "... (!)";
            }
        }

        // Format tags
        string tagsStr;
        if (todo.contains("tags") && !todo["tags"].empty())
        {
            for (size_t i = 0; i < todo["tags"].size(); ++i)
            {
                tagsStr += todo["tags"][i].get<string>();
                if (i < todo["tags"].size() - 1)
                    tagsStr += ",";
            }
            // Truncate tags if too long
            if (tagsStr.length() > static_cast<size_t>(tagsWidth - 3))
            {
                tagsStr = tagsStr.substr(0, tagsWidth - 6) + "...";
            }
        }

        // Print row with proper alignment
        cout << "| " << left << setw(idWidth) << ("[" + to_string(todo["id"].get<int>()) + "]")
             << "| " << setw(statusWidth) << statusIcon
             << "| " << setw(priorityWidth) << priorityIcon
             << "| " << setw(descWidth) << description
             << "| " << setw(dueDateWidth) << dueDateStr
             << "| " << setw(tagsWidth) << tagsStr << "|\n";
    }

    // Print table footer
    cout << "+" << string(idWidth, '-') << "+" << string(statusWidth, '-') << "+"
         << string(priorityWidth, '-') << "+" << string(descWidth, '-') << "+"
         << string(dueDateWidth, '-') << "+" << string(tagsWidth, '-') << "+\n";
}

// Mark todo as done
void TodoManager::complete(int id)
{
    for (auto &todo : todos)
    {
        if (todo["id"] == id)
        {
            todo["status"] = "DONE";
            save();
            cout << "✅ Todo #" << id << " marked as done!\n";
            return;
        }
    }
    cout << "[!] Error: Todo #" << id << " not found.\n";
}

// Delete a todo
void TodoManager::remove(int id)
{
    for (size_t i = 0; i < todos.size(); i++)
    {
        if (todos[i]["id"] == id)
        {
            todos.erase(todos.begin() + i);
            save();
            cout << "[-] Todo #" << id << " deleted.\n";
            return;
        }
    }
    cout << "[!] Error: Todo #" << id << " not found.\n";
}

// List todos by status
void TodoManager::listByStatus(const string &status)
{
    bool found = false;
    cout << "\nTodos (" << status << "):\n";
    cout << "----------------------------------------\n";

    for (const auto &todo : todos)
    {
        if (todo["status"] == status)
        {
            string icon = (status == "DONE") ? "✅" : "⏳";
            cout << "[" << todo["id"] << "] "
                 << icon << " "
                 << todo["description"] << "\n";
            found = true;
        }
    }

    if (!found)
    {
        cout << "No todos with status: " << status << "\n";
    }
    cout << "----------------------------------------\n";
}

// Search todo
void TodoManager::search(const string &keyword)
{
    bool found = false;
    cout << "\nSearch results for: \"" << keyword << "\"\n";
    cout << "-----------------------------------------------------\n";

    for (const auto &todo : todos)
    {
        string desc = todo["description"];
        // Convert to lowercase for case-insensitive search
        string descLower = desc;
        string keywordLower = keyword;

        transform(descLower.begin(), descLower.end(), descLower.begin(), ::tolower);
        transform(keywordLower.begin(), keywordLower.end(), keywordLower.begin(), ::tolower);

        if (descLower.find(keywordLower) != string::npos)
        {
            string status = todo["status"];
            string priority = todo.value("priority", "MEDIUM");
            string statusIcon = (status == "DONE") ? "✅" : "⏳";
            string priorityIcon = (priority == "HIGH") ? "🔴" : (priority == "MEDIUM") ? "🟠"
                                                                                       : "🟡";

            cout << "[" << todo["id"] << "] "
                 << statusIcon << " "
                 << priorityIcon << " "
                 << desc << "\n";
            found = true;
        }
    }

    if (!found)
    {
        cout << "No todos found matching: \"" << keyword << "\"\n";
    }
    cout << "-----------------------------------------------------\n";
}

// Edit todo
void TodoManager::edit(int id, const string &newDescription)
{
    for (auto &todo : todos)
    {
        if (todo["id"] == id)
        {
            string oldDesc = todo["description"];
            todo["description"] = newDescription;
            save();
            cout << "[*] Todo #" << id << " updated!\n";
            cout << "   Old: " << oldDesc << "\n";
            cout << "   New: " << newDescription << "\n";
            return;
        }
    }
    cout << "[!] Error: Todo #" << id << " not found.\n";
}

// Todo stats
void TodoManager::stats()
{
    int total = todos.size();
    int completed = 0;
    int inProgress = 0;
    int highPriority = 0;

    for (const auto &todo : todos)
    {
        if (todo["status"] == "DONE")
        {
            completed++;
        }
        else
        {
            inProgress++;
        }

        if (todo.value("priority", "MEDIUM") == "HIGH")
        {
            highPriority++;
        }
    }

    cout << "\nTodo Statistics:\n";
    cout << "=======================================\n";
    cout << "  Total tasks:        " << total << "\n";
    cout << "  ✅ Completed:      " << completed;
    if (total > 0)
    {
        cout << " (" << (completed * 100 / total) << "%)\n";
    }
    else
    {
        cout << "\n";
    }
    cout << "  ⌛ In Progress:    " << inProgress << "\n";
    cout << "  🔴 High Priority:  " << highPriority << "\n";
    cout << "=======================================\n";
}

// List overdue
void TodoManager::listOverdue()
{
    string today = getCurrentDate();
    bool found = false;

    cout << "\nOverdue Todos:\n";
    cout << "-----------------------------------------------------\n";

    for (const auto &todo : todos)
    {
        if (todo["status"] != "DONE")
        {
            string dueDate = todo.value("due_date", "");
            if (!dueDate.empty() && isDateBefore(dueDate, today))
            {
                string priority = todo.value("priority", "MEDIUM");
                string priorityIcon = (priority == "HIGH") ? "🔴" : (priority == "MEDIUM") ? "🟠"
                                                                                           : "🟡";

                cout << "[" << todo["id"] << "] "
                     << priorityIcon << " "
                     << todo["description"]
                     << " " << dueDate << "\n";
                found = true;
            }
        }
    }

    if (!found)
    {
        cout << "No overdue tasks!\n";
    }
    cout << "-----------------------------------------------------\n";
}

// List upcoming
void TodoManager::listUpcoming()
{
    string today = getCurrentDate();
    bool found = false;

    cout << "\nUpcoming Todos (next 7 days):\n";
    cout << "-----------------------------------------------------\n";

    // Calculate date 7 days from now
    time_t now = time(0);
    now += 7 * 24 * 60 * 60; // Add 7 days in seconds
    tm *ltm = localtime(&now);
    stringstream ss;
    ss << (1900 + ltm->tm_year) << "-"
       << setfill('0') << setw(2) << (1 + ltm->tm_mon) << "-"
       << setfill('0') << setw(2) << ltm->tm_mday;
    string weekFromNow = ss.str();

    for (const auto &todo : todos)
    {
        if (todo["status"] != "DONE")
        {
            string dueDate = todo.value("due_date", "");
            if (!dueDate.empty() &&
                !isDateBefore(dueDate, today) &&
                isDateBefore(dueDate, weekFromNow))
            {
                string priority = todo.value("priority", "MEDIUM");
                string priorityIcon = (priority == "HIGH") ? "🔴" : (priority == "MEDIUM") ? "🟠"
                                                                                           : "🟡";

                cout << "[" << todo["id"] << "] "
                     << priorityIcon << " "
                     << todo["description"].get<string>()
                     << " " << dueDate << "\n";
                found = true;
            }
        }
    }

    if (!found)
    {
        cout << "No upcoming tasks in the next 7 days.\n";
    }
    cout << "-----------------------------------------------------\n";
}

void TodoManager::listByTag(const string &tag)
{
    bool found = false;
    cout << "\nTodos with tag: \"" << tag << "\"\n";
    cout << "-----------------------------------------------------\n";

    for (const auto &todo : todos)
    {
        if (todo.contains("tags"))
        {
            for (const auto &t : todo["tags"])
            {
                if (t == tag)
                {
                    string status = todo["status"];
                    string statusIcon = (status == "DONE") ? "✅" : "⏳";

                    cout << "[" << todo["id"] << "] "
                         << statusIcon << " "
                         << todo["description"] << "\n";
                    found = true;
                    break;
                }
            }
        }
    }

    if (!found)
    {
        cout << "No todos found with tag: \"" << tag << "\"\n";
    }
    cout << "-----------------------------------------------------\n";
}

void TodoManager::listAllTags()
{
    set<string> allTags;

    for (const auto &todo : todos)
    {
        if (todo.contains("tags"))
        {
            for (const auto &tag : todo["tags"])
            {
                allTags.insert(tag);
            }
        }
    }

    if (allTags.empty())
    {
        cout << "No tags found.\n";
        return;
    }

    cout << "\nAll Tags:\n";
    cout << "-----------------------------------------------------\n";
    for (const auto &tag : allTags)
    {
        // Count todos with this tag
        int count = 0;
        for (const auto &todo : todos)
        {
            if (todo.contains("tags"))
            {
                for (const auto &t : todo["tags"])
                {
                    if (t == tag)
                    {
                        count++;
                        break;
                    }
                }
            }
        }
        cout << "  " << tag << " (" << count << " todos)\n";
    }
    cout << "-----------------------------------------------------\n";
}