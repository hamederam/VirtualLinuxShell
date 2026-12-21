#ifndef COMMAND_H
#define COMMAND_H
#include "FileSystem.h"
#include <istream>
#include <ostream>
#include <string>
#include <vector>

class Command {
public:
    virtual ~Command() = default;
    virtual std::string name() const = 0;
    virtual std::string help() const = 0;
    virtual bool execute(const std::vector<std::string>& args, FileSystem& fs,
                         std::istream& in, std::ostream& out, std::ostream& err) = 0;
};
#endif
