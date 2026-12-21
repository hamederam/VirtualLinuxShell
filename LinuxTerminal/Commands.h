#ifndef COMMANDS_H
#define COMMANDS_H
#include "Command.h"
#include <memory>
#include <map>

std::vector<std::string> tokenize(const std::string& line);
bool wildcardMatch(const std::string& pattern, const std::string& value);

class PwdCommand : public Command {
public:
 std::string name() const override { return "pwd"; }
 std::string help() const override { return "pwd - print the current virtual directory"; }
 bool execute(const std::vector<std::string>&, FileSystem&, std::istream&, std::ostream&, std::ostream&) override;
};
class CdCommand : public Command {
public:
 std::string name() const override { return "cd"; }
 std::string help() const override { return "cd [PATH] - change directory (default: home)"; }
 bool execute(const std::vector<std::string>&, FileSystem&, std::istream&, std::ostream&, std::ostream&) override;
};
class LsCommand : public Command {
public:
 std::string name() const override { return "ls"; }
 std::string help() const override { return "ls [PATH|PATTERN ...] - list sorted entries; directories end in /"; }
 bool execute(const std::vector<std::string>&, FileSystem&, std::istream&, std::ostream&, std::ostream&) override;
};
class FileCommand : public Command {
public:
 std::string name() const override { return "file"; }
 std::string help() const override { return "file PATH [TEXT] - create an empty/text file or show its virtual metadata"; }
 bool execute(const std::vector<std::string>&, FileSystem&, std::istream&, std::ostream&, std::ostream&) override;
};
class MvCommand : public Command {
public:
 std::string name() const override { return "mv"; }
 std::string help() const override { return "mv SOURCE DESTINATION - move or rename a virtual node"; }
 bool execute(const std::vector<std::string>&, FileSystem&, std::istream&, std::ostream&, std::ostream&) override;
};
class NanoCommand : public Command {
public:
 std::string name() const override { return "nano"; }
 std::string help() const override { return "nano PATH - edit a virtual file; enter a single . line to save"; }
 bool execute(const std::vector<std::string>&, FileSystem&, std::istream&, std::ostream&, std::ostream&) override;
};
class ExitCommand : public Command {
public:
 std::string name() const override { return "exit"; }
 std::string help() const override { return "exit - leave the virtual shell"; }
 bool execute(const std::vector<std::string>&, FileSystem&, std::istream&, std::ostream&, std::ostream&) override;
};
class MkdirCommand : public Command {
public:
 std::string name() const override { return "mkdir"; }
 std::string help() const override { return "mkdir PATH - create a directory (extra feature)"; }
 bool execute(const std::vector<std::string>&, FileSystem&, std::istream&, std::ostream&, std::ostream&) override;
};
class RmCommand : public Command {
public:
 std::string name() const override { return "rm"; }
 std::string help() const override { return "rm [-r] PATH - remove a virtual file/directory (extra feature)"; }
 bool execute(const std::vector<std::string>&, FileSystem&, std::istream&, std::ostream&, std::ostream&) override;
};
class TreeCommand : public Command {
 void printTree(const Directory* dir, std::ostream& out, const std::string& prefix) const;
public:
 std::string name() const override { return "tree"; }
 std::string help() const override { return "tree [PATH] - recursively display the directory tree (extra feature)"; }
 bool execute(const std::vector<std::string>&, FileSystem&, std::istream&, std::ostream&, std::ostream&) override;
};
class HelpCommand : public Command {
 const std::map<std::string, std::unique_ptr<Command>>* registry_;
public:
 explicit HelpCommand(const std::map<std::string, std::unique_ptr<Command>>* r) : registry_(r) {}
 std::string name() const override { return "help"; }
 std::string help() const override { return "help - show available commands"; }
 bool execute(const std::vector<std::string>&, FileSystem&, std::istream&, std::ostream&, std::ostream&) override;
};
#endif
