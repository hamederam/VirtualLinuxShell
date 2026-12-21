#include "Shell.h"
#include <iostream>

Shell::Shell() : running_(true) { registerCommands(); }
void Shell::registerCommands() {
    commands_["pwd"] = std::unique_ptr<Command>(new PwdCommand());
    commands_["cd"] = std::unique_ptr<Command>(new CdCommand());
    commands_["ls"] = std::unique_ptr<Command>(new LsCommand());
    commands_["file"] = std::unique_ptr<Command>(new FileCommand());
    commands_["mv"] = std::unique_ptr<Command>(new MvCommand());
    commands_["nano"] = std::unique_ptr<Command>(new NanoCommand());
    commands_["exit"] = std::unique_ptr<Command>(new ExitCommand());
    commands_["mkdir"] = std::unique_ptr<Command>(new MkdirCommand());
    commands_["rm"] = std::unique_ptr<Command>(new RmCommand());
    commands_["tree"] = std::unique_ptr<Command>(new TreeCommand());
    commands_["help"] = std::unique_ptr<Command>(new HelpCommand(&commands_));
}
bool Shell::executeLine(const std::string& line, std::istream& in, std::ostream& out, std::ostream& err) {
    std::vector<std::string> args=tokenize(line);
    if (args.empty()) return running_;
    history_.push_back(line);
    auto it=commands_.find(args[0]);
    if (it==commands_.end()) { err<<args[0]<<": command not found\n"; return running_; }
    args.erase(args.begin());
    running_=it->second->execute(args,fs_,in,out,err);
    return running_;
}
void Shell::run(std::istream& in, std::ostream& out, std::ostream& err, bool interactive) {
    std::string line;
    while (running_) {
        if (interactive) out<<fs_.pwd()<<" $ ";
        if (!std::getline(in,line)) break;
        executeLine(line,in,out,err);
    }
}
