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

// Constructor - default filename
TodoManager::TodoManager()
{
    std::string homeDir = getHomeDirectory();
    std::string configDir = homeDir + "/.todocpp";

    // Create config directory if it doesn't exist
    if (!createDirectory(configDir))
    {
        std::cerr << "⚠️  Warning: Could not create config directory. Using current directory.\n";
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
        cerr << "❌ Error: Cannot save to file!\n";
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

    string priorityIcon = (priority == "HIGH") ? "🔴" : (priority == "MEDIUM") ? "🟡"
                                                                               : "🟢";

    cout << "✅ Todo added! (ID: " << todo["id"]
         << ", Priority: " << priorityIcon << " " << priority;

    if (!dueDate.empty())
    {
        cout << ", Due: 📅 " << dueDate;
    }

    if (!tags.empty())
    {
        cout << ", Tags: 🏷️  " << tags;
    }

    cout << ")\n";
}
// List all todos
void TodoManager::list()
{
    if (todos.empty())
    {
        cout << "📝 No todos yet. Add one with: todo add \"your task\"\n";
        return;
    }

    string today = getCurrentDate();

    cout << "\n📋 Your Todos:\n";
    cout << "─────────────────────────────────────────────────────────────\n";
    for (const auto &todo : todos)
    {
        string status = todo["status"];
        string priority = todo.value("priority", "MEDIUM");
        string dueDate = todo.value("due_date", "");

        string statusIcon = (status == "DONE") ? "✅" : "⏳";
        string priorityIcon = (priority == "HIGH") ? "🔴" : (priority == "MEDIUM") ? "🟡"
                                                                                   : "🟢";

        cout << "[" << todo["id"] << "] "
             << statusIcon << " "
             << priorityIcon << " "
             << todo["description"];

        if (!dueDate.empty())
        {
            cout << " 📅 " << dueDate;
            if (status != "DONE" && isDateBefore(dueDate, today))
            {
                cout << " ⚠️ OVERDUE";
            }
        }

        // Show tags
        if (todo.contains("tags") && !todo["tags"].empty())
        {
            cout << " 🏷️  ";
            for (size_t i = 0; i < todo["tags"].size(); i++)
            {
                cout << todo["tags"][i];
                if (i < todo["tags"].size() - 1)
                    cout << ", ";
            }
        }

        cout << "\n";
    }
    cout << "─────────────────────────────────────────────────────────────\n";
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
    cout << "❌ Error: Todo #" << id << " not found.\n";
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
            cout << "🗑️  Todo #" << id << " deleted.\n";
            return;
        }
    }
    cout << "❌ Error: Todo #" << id << " not found.\n";
}

// List todos by status
void TodoManager::listByStatus(const string &status)
{
    bool found = false;
    cout << "\n📋 Todos (" << status << "):\n";
    cout << "────────────────────────────────────────\n";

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
    cout << "────────────────────────────────────────\n";
}
// Search todo
void TodoManager::search(const string &keyword)
{
    bool found = false;
    cout << "\n🔍 Search results for: \"" << keyword << "\"\n";
    cout << "─────────────────────────────────────────────────────\n";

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
            string priorityIcon = (priority == "HIGH") ? "🔴" : (priority == "MEDIUM") ? "🟡"
                                                                                       : "🟢";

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
    cout << "─────────────────────────────────────────────────────\n";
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
            cout << "✏️  Todo #" << id << " updated!\n";
            cout << "   Old: " << oldDesc << "\n";
            cout << "   New: " << newDescription << "\n";
            return;
        }
    }
    cout << "❌ Error: Todo #" << id << " not found.\n";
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

    cout << "\n📊 Todo Statistics:\n";
    cout << "═══════════════════════════════════════\n";
    cout << "  Total tasks:        " << total << "\n";
    cout << "  ✅ Completed:       " << completed;
    if (total > 0)
    {
        cout << " (" << (completed * 100 / total) << "%)\n";
    }
    else
    {
        cout << "\n";
    }
    cout << "  ⏳ In Progress:     " << inProgress << "\n";
    cout << "  🔴 High Priority:   " << highPriority << "\n";
    cout << "═══════════════════════════════════════\n";
}

// list overdue
void TodoManager::listOverdue()
{
    string today = getCurrentDate();
    bool found = false;

    cout << "\n⚠️  Overdue Todos:\n";
    cout << "─────────────────────────────────────────────────────────────\n";

    for (const auto &todo : todos)
    {
        if (todo["status"] != "DONE")
        {
            string dueDate = todo.value("due_date", "");
            if (!dueDate.empty() && isDateBefore(dueDate, today))
            {
                string priority = todo.value("priority", "MEDIUM");
                string priorityIcon = (priority == "HIGH") ? "🔴" : (priority == "MEDIUM") ? "🟡"
                                                                                           : "🟢";

                cout << "[" << todo["id"] << "] "
                     << priorityIcon << " "
                     << todo["description"]
                     << " 📅 " << dueDate << "\n";
                found = true;
            }
        }
    }

    if (!found)
    {
        cout << "No overdue tasks! 🎉\n";
    }
    cout << "─────────────────────────────────────────────────────────────\n";
}
// list upcomming
void TodoManager::listUpcoming()
{
    string today = getCurrentDate();
    bool found = false;

    cout << "\n📅 Upcoming Todos (next 7 days):\n";
    cout << "─────────────────────────────────────────────────────────────\n";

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
                string priorityIcon = (priority == "HIGH") ? "🔴" : (priority == "MEDIUM") ? "🟡"
                                                                                           : "🟢";

                cout << "[" << todo["id"] << "] "
                     << priorityIcon << " "
                     << todo["description"]
                     << " 📅 " << dueDate << "\n";
                found = true;
            }
        }
    }

    if (!found)
    {
        cout << "No upcoming tasks in the next 7 days.\n";
    }
    cout << "─────────────────────────────────────────────────────────────\n";
}

void TodoManager::listByTag(const string &tag)
{
    bool found = false;
    cout << "\n🏷️  Todos with tag: \"" << tag << "\"\n";
    cout << "─────────────────────────────────────────────────────────────\n";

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
    cout << "─────────────────────────────────────────────────────────────\n";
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

    cout << "\n🏷️  All Tags:\n";
    cout << "─────────────────────────────────────────────────────────────\n";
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
    cout << "─────────────────────────────────────────────────────────────\n";
}