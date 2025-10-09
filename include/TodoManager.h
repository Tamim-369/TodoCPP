#ifndef TODOMANAGER_H
#define TODOMANAGER_H

#include <string>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

class TodoManager
{
private:
    std::string filename;
    json todos;

    void load();
    void save();
    std::string formatTodo(const json &todo, bool showId = true) const;

public:
    TodoManager();
    TodoManager(const std::string &file);
    void add(const std::string &description,
             const std::string &priority = "MEDIUM",
             const std::string &dueDate = "",
             const std::string &tags = "");
    void list();
    void listByStatus(const std::string &status);
    void search(const std::string &keyword);
    void complete(int id);
    void interactivePick();
    void remove(int id);
    void edit(int id, const std::string &description,
              const std::string &priority = "MEDIUM",
              const std::string &dueDate = "",
              const std::string &tags = "");
    void stats();
    void listOverdue();
    void listUpcoming();
    void listByTag(const std::string &tag);
    void listAllTags();
};

#endif