# 📝 TodoCLI

> A powerful, lightning-fast command-line todo list manager built with modern C++17

[![C++](https://img.shields.io/badge/C%2B%2B-17-blue.svg)](https://en.cppreference.com/w/cpp/17)
[![License](https://img.shields.io/badge/license-MIT-green.svg)](LICENSE)
[![Platform](https://img.shields.io/badge/platform-Linux-lightgrey.svg)](https://www.linux.org/)

## ✨ Features

- ⚡ **Blazingly Fast** - Written in C++ for maximum performance
- 🎯 **Priority Levels** - HIGH, MEDIUM, LOW with visual indicators (🔴🟡🟢)
- 📅 **Due Dates** - Never miss a deadline with overdue warnings
- 🏷️ **Tags & Categories** - Organize with multiple tags per task
- 🔍 **Powerful Search** - Find tasks instantly with keyword search
- 📊 **Statistics** - Track your productivity with detailed stats
- 💾 **JSON Storage** - Human-readable, easy to backup
- 🌈 **Clean Interface** - Beautiful terminal output with emojis
- 🔄 **Filter & Sort** - View tasks by status, priority, or tags

## 🚀 Quick Start

### One-Line Install

```bash
curl -sSL https://raw.githubusercontent.com/Tamim-369/TodoCLI/main/install.sh | bash
```

## Try it out

```bash
todo add "Learn C++" HIGH 2025-10-15 "coding,learning"
todo list
todo done 1
```

## 📦 Installation

### Automatic Installation (Recommended)

```bash
curl -sSL https://raw.githubusercontent.com/Tamim-369/TodoCLI/main/install.sh | bash
```

## 📖 Usage

### Basic Commands

```bash
# Add a task
todo add "Buy groceries"
todo add "Fix bug" HIGH 2025-10-08
todo add "Code review" MEDIUM 2025-10-12 "work,review"

# List tasks
todo list                    # All tasks
todo list IN_PROGRESS        # Only pending tasks
todo list DONE               # Only completed tasks

# Complete a task
todo done 1                  # Mark task #1 as done

# Delete a task
todo delete 2                # Delete task #2

# Edit a task
todo edit 1 "Updated task description"

# Search
todo search "bug"            # Find tasks containing "bug"

```

### Advanced Features

```bash
# View overdue tasks
todo overdue

# View upcoming tasks (next 7 days)
todo upcoming

# Filter by tags
todo tag work                # Show all work-related tasks
todo tags                    # List all available tags

# View statistics
todo stats                   # Productivity overview
```

# 🎨 Examples

## Daily Workflow

```bash
# Morning routine
todo add "Check emails" HIGH 2025-10-07 "work,daily"
todo add "Team standup" HIGH 2025-10-07 "work,meeting"
todo add "Review PRs" MEDIUM 2025-10-07 "work,code"

# Personal tasks
todo add "Gym workout" MEDIUM 2025-10-07 "health,daily"
todo add "Call mom" HIGH 2025-10-07 "personal,family"

# Check your day
todo ls IN_PROGRESS
todo overdue

# Search and look all todos
todo list
```

## Output Example

```bash
📋 Your Todos:
────────────────────────────────────────────────────────────
[1] ⏳ 🔴 Submit project 📅 2025-10-10 🏷️ work, urgent
[2] ⏳ 🟡 Code review 📅 2025-10-12 🏷️ work, code
[3] ✅ 🟢 Buy groceries 🏷️ personal, shopping
────────────────────────────────────────────────────────────
```

## 🎯 Command Reference

| Command                               | Description                | Example                                  |
| ------------------------------------- | -------------------------- | ---------------------------------------- |
| `add <desc> [priority] [date] [tags]` | Add a new task             | `todo add "Task" HIGH 2025-10-10 "work"` |
| `list [status]`                       | List all or filtered tasks | `todo list IN_PROGRESS`                  |
| `done <id>`                           | Mark task as completed     | `todo done 1`                            |
| `delete <id>`                         | Delete a task              | `todo delete 2`                          |
| `edit <id> <desc>`                    | Edit task description      | `todo edit 1 "New desc"`                 |
| `search <keyword>`                    | Search tasks               | `todo search "bug"`                      |
| `tag <name>`                          | Filter by tag              | `todo tag work`                          |
| `tags`                                | List all tags              | `todo tags`                              |
| `overdue`                             | Show overdue tasks         | `todo overdue`                           |
| `upcoming`                            | Show tasks due soon        | `todo upcoming`                          |
| `stats`                               | View statistics            | `todo stats`                             |
| `help`                                | Show help message          | `todo help`                              |

## 📂 Data Storage

Your todos are stored at `~/.todocpp/todos.json`
The JSON format is human-readable and easy to backup:

```json
{
  "tasks": [
    {
      "id": 1,
      "description": "Learn C++",
      "status": "IN_PROGRESS",
      "priority": "HIGH",
      "created_at": "2025-10-06",
      "due_date": "2025-10-15",
      "tags": ["coding", "learning"]
    }
  ]
}
```

# 🗑️ Uninstallation

## Automatic Uninstall

```bash
curl -sSL https://raw.githubusercontent.com/Tamim-369/TodoCLI/main/uninstall.sh | bash
```
