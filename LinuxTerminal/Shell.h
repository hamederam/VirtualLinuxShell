#ifndef SHELL_H
#define SHELL_H
#include "Commands.h"
#include <map>
#include <memory>
#include <string>
#include <vector>

class Shell {
    FileSystem fs_;
    std::map<std::string, std::unique_ptr<Command>> commands_;
    std::vector<std::string> history_;
    bool running_;
    void registerCommands();
public:
    Shell();
    FileSystem& fileSystem() { return fs_; }
    bool executeLine(const std::string& line, std::istream& in, std::ostream& out, std::ostream& err);
    void run(std::istream& in, std::ostream& out, std::ostream& err, bool interactive = true);
};
#endif
