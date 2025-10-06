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

public:
    TodoManager();
    TodoManager(const std::string &file);
    void edit(int id, const std::string &newDescription);
    void stats();
    void add(const std::string &description,
             const std::string &priority = "MEDIUM",
             const std::string &dueDate = "",
             const std::string &tags = "");
    void list();
    void search(const std::string &keyword);
    void complete(int id);
    void remove(int id);
    void listByStatus(const std::string &status);
    void listOverdue();
    void listUpcoming();
    void listByTag(const std::string &tag);
    void listAllTags();
};

#endif