#include "../include/TodoManager.h"
#include <iostream>
#include <fstream>
#include <algorithm>
#include <ctime>
#include <sstream>
#include <iomanip>
#include <set>
#include <string>
#include <cstdlib>
#include <cstdio>
#include <memory>
#include <array>
#include <unistd.h>
#include <sys/stat.h>
#include <cerrno>
#ifdef _WIN32
#include <windows.h> // For terminal width (Windows)
#else
#include <sys/ioctl.h> // For terminal width (Unix-like)
#include <unistd.h>
#endif

using namespace std;

// Helper function to check if stdout is a terminal
bool isTerminalOutput()
{
    return isatty(STDOUT_FILENO);
}

// Helper function to get home directory
std::string getHomeDirectory()
{
    const char *home = std::getenv("HOME");
    return home ? std::string(home) : ".";
}

// ANSI color codes (only used if isTerminalOutput())
const string RESET = isTerminalOutput() ? "\033[0m" : "";
const string GREEN = isTerminalOutput() ? "\033[32m" : "";
const string RED = isTerminalOutput() ? "\033[31m" : "";
const string YELLOW = isTerminalOutput() ? "\033[33m" : "";
const string GRAY = isTerminalOutput() ? "\033[90m" : "";
const string BOLD = isTerminalOutput() ? "\033[1m" : "";
const string CYAN = isTerminalOutput() ? "\033[36m" : "";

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

// Helper function to check if fzf is available
bool isFzfAvailable()
{
    auto pipe = std::unique_ptr<FILE, decltype(&pclose)>(
        popen("command -v fzf", "r"), pclose);
    return pipe != nullptr;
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
// Format todo
string TodoManager::formatTodo(const json &todo, bool showId) const
{
    string line = "";

    // ─── ID ───────────────────────────────────────
    if (showId)
    {
        line += BOLD + "[" + to_string(todo["id"].get<int>()) + "]" + RESET + " ";
    }

    // ─── STATUS & PRIORITY ────────────────────────
    bool isDone = (todo["status"] == "DONE");
    string priority = todo.value("priority", "MEDIUM");

    if (isDone)
    {
        line += GREEN + "✅" + RESET + " ";
    }
    else
    {
        if (priority == "HIGH")
            line += RED + "🔴" + RESET + " ";
        else if (priority == "MEDIUM")
            line += YELLOW + "🟠" + RESET + " ";
        else
            line += GRAY + "🟡" + RESET + " ";
    }

    // ─── DESCRIPTION ──────────────────────────────
    string desc = todo["description"].get<string>();
    // Optional: truncate very long descriptions (e.g., >80 chars)
    // if (desc.length() > 80) desc = desc.substr(0, 77) + "...";
    line += desc;

    // ─── DUE DATE ─────────────────────────────────
    if (todo.contains("due_date"))
    {
        string due = todo["due_date"];
        string today = getCurrentDate();
        string dueStr = " 📅 " + due;

        if (!isDone && isDateBefore(due, today))
        {
            // Overdue → red and bold
            line += " " + RED + BOLD + dueStr + " (!)" + RESET;
        }
        else
        {
            line += GRAY + dueStr + RESET;
        }
    }

    // ─── TAGS ─────────────────────────────────────
    if (todo.contains("tags") && !todo["tags"].empty())
    {
        line += GRAY;
        for (size_t i = 0; i < todo["tags"].size(); ++i)
        {
            line += " #" + todo["tags"][i].get<string>();
        }
        line += RESET;
    }

    return line;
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
        cerr << RED << "Error: Cannot save to file!" << RESET << "\n";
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
        json tagArray = json::array();
        stringstream ss(tags);
        string tag;
        while (getline(ss, tag, ','))
        {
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

    // Terminal detection for colors
    bool useColor = isTerminalOutput();
    string RESET = useColor ? "\033[0m" : "";
    string GREEN = useColor ? "\033[32m" : "";

    string priorityIcon = (priority == "HIGH") ? "🔴" : (priority == "MEDIUM") ? "🟠"
                                                                               : "🟡";

    cout << GREEN << "[+] Todo added! (ID: " << todo["id"]
         << ", Priority: " << priorityIcon << " " << priority;

    if (!dueDate.empty())
    {
        cout << ", Due: " << dueDate;
    }

    if (!tags.empty())
    {
        cout << ", Tags: " << tags;
    }

    cout << ")" << RESET << "\n";
}

// List all todos
void TodoManager::ls()
{
    if (todos.empty())
    {
        cout << "No todos. Add one: todo add \"task\"\n";
        return;
    }

    // Optional: sort (overdue/high-priority first)
    auto sorted = todos;
    string today = getCurrentDate();
    sort(sorted.begin(), sorted.end(), [&](const auto &a, const auto &b)
         {
        bool overdueA = (a["status"] != "DONE") && a.contains("due_date") && isDateBefore(a["due_date"], today);
        bool overdueB = (b["status"] != "DONE") && b.contains("due_date") && isDateBefore(b["due_date"], today);
        if (overdueA != overdueB) return overdueA > overdueB;
        if (a.value("priority", "MEDIUM") != b.value("priority", "MEDIUM"))
            return a.value("priority", "MEDIUM") == "HIGH";
        return a["id"] < b["id"]; });

    cout << "\nYour Todos:\n";
    for (const auto &todo : sorted)
    {
        cout << formatTodo(todo) << "\n";
    }
    cout << "\n";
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
            cout << GREEN << "✅ Todo #" << id << " marked as done!" << RESET << "\n";
            return;
        }
    }
    cout << RED << "[!] Error: Todo #" << id << " not found." << RESET << "\n";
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

    vector<json> matches;
    for (const auto &t : todos)
    {
        if (t["status"] == status)
            matches.push_back(t);
    }

    if (matches.empty())
    {
        cout << "\n"
             << GRAY << "No todos with status: " << status << RESET << "\n\n";
        return;
    }

    string header;
    if (status == "DONE")
    {
        header = GREEN + "✅ Completed" + RESET;
    }
    else
    {
        header = YELLOW + "⏳ In Progress" + RESET;
    }

    cout << "\n"
         << header << ":\n";
    for (const auto &todo : matches)
    {
        cout << formatTodo(todo) << "\n";
    }
    cout << "\n";
}

// Search todo
void TodoManager::search(const string &keyword)
{
    if (keyword.empty())
    {
        cout << "\n🔍 Please provide a search term.\n\n";
        return;
    }

    vector<json> matches;
    string kLower = keyword;
    transform(kLower.begin(), kLower.end(), kLower.begin(), ::tolower);

    for (const auto &t : todos)
    {
        string desc = t["description"];
        string dLower = desc;
        transform(dLower.begin(), dLower.end(), dLower.begin(), ::tolower);
        if (dLower.find(kLower) != string::npos)
        {
            matches.push_back(t);
        }
    }

    // Use ANSI only if outputting to terminal
    bool useColor = isatty(STDOUT_FILENO);
    string RESET = useColor ? "\033[0m" : "";
    string BOLD = useColor ? "\033[1m" : "";
    string GRAY = useColor ? "\033[90m" : "";

    if (matches.empty())
    {
        cout << "\n"
             << GRAY << "No todos found matching: \"" << keyword << "\"" << RESET << "\n\n";
        return;
    }
    string divider = string(50, '-'); // UTF-8 bytes for '─'
    cout << "\n"
         << BOLD << "🔍 Search results for: \"" << keyword << "\"" << RESET
         << "\n"
         << divider << "\n";

    for (const auto &todo : matches)
    {
        cout << formatTodo(todo) << "\n";
    }
    cout << "\n";
}

// Edit todo
void TodoManager::edit(int id,
                       const string &newDescription,
                       const string &newPriority,
                       const string &newDueDate,
                       const string &newTags)
{
    for (auto &todo : todos)
    {
        if (todo["id"] == id)
        {
            // Update description (required)
            if (!newDescription.empty())
            {
                todo["description"] = newDescription;
            }

            // Update priority
            if (!newPriority.empty())
            {
                if (newPriority == "HIGH" || newPriority == "MEDIUM" || newPriority == "LOW")
                {
                    todo["priority"] = newPriority;
                }
                else
                {
                    cout << YELLOW << "⚠️  Warning: Ignoring invalid priority '"
                         << newPriority << "'. Use HIGH/MEDIUM/LOW." << RESET << "\n";
                }
            }

            // Update due date
            if (!newDueDate.empty())
            {
                // Optional: validate date format YYYY-MM-DD
                todo["due_date"] = newDueDate;
            }
            else if (newDueDate == "")
            {
                // If user passes empty string explicitly, remove due_date
                // But in CLI, we'll only set if provided
            }

            // Update tags
            if (!newTags.empty())
            {
                json tagArray = json::array();
                stringstream ss(newTags);
                string tag;
                while (getline(ss, tag, ','))
                {
                    tag.erase(0, tag.find_first_not_of(" \t"));
                    tag.erase(tag.find_last_not_of(" \t") + 1);
                    if (!tag.empty())
                    {
                        tagArray.push_back(tag);
                    }
                }
                todo["tags"] = tagArray;
            }

            save();

            // Show updated todo
            cout << GREEN << "[*] Todo #" << id << " updated!" << RESET << "\n";
            cout << formatTodo(todo) << "\n\n";
            return;
        }
    }
    cout << RED << "[!] Error: Todo #" << id << " not found." << RESET << "\n";
}

void TodoManager::stats()
{

    int total = static_cast<int>(todos.size());
    int completed = 0;
    int inProgress = 0;
    int highPriority = 0;

    for (const auto &todo : todos)
    {
        if (todo["status"] == "DONE")
            completed++;
        else
            inProgress++;

        if (todo.value("priority", "MEDIUM") == "HIGH")
            highPriority++;
    }

    int completionPercent = (total > 0) ? (completed * 100 / total) : 0;

    cout << "\n"
         << BOLD << "📊 Todo Statistics" << RESET << "\n";
    cout << string(40, '-') << "\n";
    cout << "  " << BOLD << "Total tasks:" << RESET << "        " << total << "\n";
    cout << "  " << GREEN << "✅ Completed:" << RESET << "       " << completed;
    if (total > 0)
    {
        cout << " " << GRAY << "(" << completionPercent << "%)" << RESET;
    }
    cout << "\n";
    cout << "  " << YELLOW << "⏳ In Progress:" << RESET << "    " << inProgress << "\n";
    cout << "  " << RED << "🔴 High Priority:" << RESET << "  " << highPriority << "\n";
    cout << "\n";
}
// List overdue
void TodoManager::listOverdue()
{
    vector<json> overdue;
    string today = getCurrentDate();
    for (const auto &t : todos)
    {
        if (t["status"] != "DONE" && t.contains("due_date"))
        {
            if (isDateBefore(t["due_date"], today))
            {
                overdue.push_back(t);
            }
        }
    }

    if (overdue.empty())
    {
        cout << "\nNo overdue tasks!\n\n";
        return;
    }

    cout << "\n🔴 Overdue Todos:\n";
    for (const auto &todo : overdue)
    {
        cout << formatTodo(todo) << "\n";
    }
    cout << "\n";
}
// List upcoming
void TodoManager::listUpcoming()
{
    string today = getCurrentDate();

    // Calculate date 7 days from now
    time_t now = time(0);
    now += 7 * 24 * 60 * 60; // Add 7 days in seconds
    tm *ltm = localtime(&now);
    if (!ltm)
    {
        cerr << "Error: Could not compute upcoming date.\n";
        return;
    }

    stringstream ss;
    ss << (1900 + ltm->tm_year) << "-"
       << setfill('0') << setw(2) << (1 + ltm->tm_mon) << "-"
       << setfill('0') << setw(2) << ltm->tm_mday;
    string weekFromNow = ss.str();

    // Collect upcoming todos
    vector<json> upcoming;
    for (const auto &todo : todos)
    {
        if (todo["status"] != "DONE")
        {
            string dueDate = todo.value("due_date", "");
            if (!dueDate.empty() &&
                !isDateBefore(dueDate, today) && // not in the past
                isDateBefore(dueDate, weekFromNow))
            { // but before 7 days from now
                upcoming.push_back(todo);
            }
        }
    }

    // Output
    cout << "\n📅 Upcoming Todos (next 7 days):\n";
    if (upcoming.empty())
    {
        cout << "No upcoming tasks in the next 7 days.\n\n";
        return;
    }

    for (const auto &todo : upcoming)
    {
        cout << formatTodo(todo) << "\n";
    }
    cout << "\n";
}

void TodoManager::listByTag(const string &tag)
{
    vector<json> matches;
    for (const auto &t : todos)
    {
        if (t.contains("tags"))
        {
            for (const auto &t2 : t["tags"])
            {
                if (t2 == tag)
                {
                    matches.push_back(t);
                    break;
                }
            }
        }
    }

    if (matches.empty())
    {
        cout << "\nNo todos found with tag: \"" << tag << "\"\n\n";
        return;
    }

    cout << BOLD << "\nTodos with tag: #" << RESET << tag << "\n";
    for (const auto &todo : matches)
    {
        cout << formatTodo(todo) << "\n";
    }
    cout << "\n";
}

void TodoManager::listAllTags()
{

    set<string> allTags;

    // Collect all unique tags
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
        cout << "\n"
             << GRAY << "No tags found." << RESET << "\n\n";
        return;
    }

    cout << "\n"
         << BOLD << "🏷️  All Tags" << RESET << "\n";
    cout << string(30, '-') << "\n";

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

        cout << "  " << CYAN << "#" << tag << RESET
             << GRAY << " (" << count << ")" << RESET << "\n";
    }
    cout << "\n";
}

void TodoManager::interactivePick()
{
    // Terminal detection for ANSI colors
    bool useColor = isTerminalOutput();
    string RESET = useColor ? "\033[0m" : "";
    string BOLD = useColor ? "\033[1m" : "";
    string GREEN = useColor ? "\033[32m" : "";
    string YELLOW = useColor ? "\033[33m" : "";
    string RED = useColor ? "\033[31m" : "";
    string CYAN = useColor ? "\033[36m" : "";
    string GRAY = useColor ? "\033[90m" : "";

    // Check if fzf is available
    if (!isFzfAvailable())
    {
        cout << RED << BOLD << "❌ fzf is not installed." << RESET << "\n";
        cout << GRAY << "Install fzf to use interactive picking:\n";
        cout << "  Linux: sudo apt install fzf\n";
        cout << "  macOS: brew install fzf\n";
        cout << "  Windows (WSL): sudo apt install fzf" << RESET << "\n\n";
        return;
    }

    // Check if there are todos
    if (todos.empty())
    {
        cout << YELLOW << "📭 No todos found.\n"
             << RESET;
        cout << "Add one with: " << CYAN << "todo add \"Your task\"" << RESET << "\n\n";
        return;
    }

    // Header
    cout << BOLD << CYAN << "🎯 Interactive Todo Picker" << RESET << "\n";
    cout << GRAY << "Select a todo to edit (press ESC or Ctrl+C to cancel)" << RESET << "\n";
    cout << string(50, '-') << "\n";

    // Build input for fzf
    string input;
    for (const auto &todo : todos)
    {
        string line = "[" + to_string(todo["id"].get<int>()) + "] " + todo["description"].get<string>();
        if (todo.contains("due_date"))
        {
            line += " 📅" + todo["due_date"].get<string>();
        }
        if (todo.contains("tags") && !todo["tags"].empty())
        {
            line += " #";
            for (size_t i = 0; i < todo["tags"].size(); ++i)
            {
                if (i > 0)
                    line += ",";
                line += todo["tags"][i].get<string>();
            }
        }
        input += line + "\n";
    }

    // Write to temp file
    string tempFile = "/tmp/todo_pick_" + to_string(getpid());
    ofstream tmp(tempFile);
    if (!tmp.is_open())
    {
        cout << RED << "❌ Failed to create temporary file.\n"
             << RESET;
        return;
    }
    tmp << input;
    tmp.close();

    // Launch fzf
    string cmd = "cat " + tempFile + " | fzf --height=40% --layout=reverse --border --prompt='> '";
    auto pipe = unique_ptr<FILE, decltype(&pclose)>(popen(cmd.c_str(), "r"), pclose);

    string selected;
    if (pipe)
    {
        char buffer[1024];
        if (fgets(buffer, sizeof(buffer), pipe.get()) != nullptr)
        {
            selected = string(buffer);
            // Trim trailing newline
            if (!selected.empty() && selected.back() == '\n')
                selected.pop_back();
            if (!selected.empty() && selected.back() == '\r')
                selected.pop_back();
        }
    }

    // Clean up temp file
    ::remove(tempFile.c_str());

    // Handle no selection
    if (selected.empty())
    {
        cout << "\n"
             << GRAY << "ℹ️  Operation cancelled." << RESET << "\n\n";
        return;
    }

    // Parse ID from "[123] ..."
    size_t start = selected.find('[');
    size_t end = selected.find(']');
    if (start == string::npos || end == string::npos || end <= start)
    {
        cout << RED << "❌ Could not parse todo ID from selection.\n"
             << RESET;
        return;
    }

    string idStr = selected.substr(start + 1, end - start - 1);
    int id = 0;
    try
    {
        id = stoi(idStr);
    }
    catch (...)
    {
        cout << RED << "❌ Invalid ID: " << idStr << "\n"
             << RESET;
        return;
    }

    // Find the todo
    json *target = nullptr;
    for (auto &todo : todos)
    {
        if (todo["id"] == id)
        {
            target = &todo;
            break;
        }
    }

    if (!target)
    {
        cout << RED << "❌ Todo #" << id << " not found.\n"
             << RESET;
        return;
    }

    // === EDIT MODE ===
    cout << "\n"
         << BOLD << GREEN << "✏️  Editing Todo #" << id << RESET << "\n";
    cout << GRAY << "Press Enter to keep current value.\n"
         << RESET << "\n";

    // Description
    string curDesc = target->value("description", "");
    cout << "Description [" << curDesc << "]: ";
    string newDesc;
    getline(cin, newDesc);

    // Priority
    string curPrio = target->value("priority", "MEDIUM");
    cout << "Priority [" << curPrio << "] (HIGH/MEDIUM/LOW): ";
    string newPriority;
    getline(cin, newPriority);
    if (!newPriority.empty())
    {
        if (newPriority != "HIGH" && newPriority != "MEDIUM" && newPriority != "LOW")
        {
            cout << YELLOW << "⚠️  Invalid priority. Keeping: " << curPrio << RESET << "\n";
            newPriority = "";
        }
    }

    // Due date
    string curDue = target->value("due_date", "");
    cout << "Due date [" << (curDue.empty() ? "none" : curDue) << "] (YYYY-MM-DD): ";
    string newDue;
    getline(cin, newDue);
    if (!newDue.empty())
    {
        if (newDue.length() != 10 || newDue[4] != '-' || newDue[7] != '-')
        {
            cout << YELLOW << "⚠️  Invalid date format. Keeping current." << RESET << "\n";
            newDue = "";
        }
    }

    // Tags
    string curTags = "";
    if (target->contains("tags"))
    {
        for (size_t i = 0; i < (*target)["tags"].size(); ++i)
        {
            if (i > 0)
                curTags += ",";
            curTags += (*target)["tags"][i].get<string>();
        }
    }
    cout << "Tags [" << (curTags.empty() ? "none" : curTags) << "] (comma-separated): ";
    string newTags;
    getline(cin, newTags);

    // Apply changes
    if (!newDesc.empty())
        (*target)["description"] = newDesc;
    if (!newPriority.empty())
        (*target)["priority"] = newPriority;
    if (!newDue.empty())
        (*target)["due_date"] = newDue;
    if (!newTags.empty())
    {
        json tagArray = json::array();
        stringstream ss(newTags);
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
        (*target)["tags"] = tagArray;
    }

    // Save and confirm
    save();
    cout << "\n"
         << BOLD << GREEN << "✅ Todo #" << id << " updated successfully!" << RESET << "\n";
    cout << formatTodo(*target) << "\n\n";
}
