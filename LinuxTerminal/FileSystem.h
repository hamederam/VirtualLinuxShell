#ifndef FILESYSTEM_H
#define FILESYSTEM_H
#include "Directory.h"
#include "File.h"
#include <memory>
#include <string>
#include <vector>

class FileSystem {
    std::unique_ptr<Directory> root_;
    Directory* cwd_;
    static std::vector<std::string> split(const std::string& path);
    std::string expandHome(const std::string& path) const;
public:
    FileSystem();
    Directory* root() const { return root_.get(); }
    Directory* cwd() const { return cwd_; }
    std::string pwd() const;
    Node* resolve(const std::string& path) const;
    Directory* resolveDirectory(const std::string& path) const;
    bool changeDirectory(const std::string& path, std::string& error);
    bool createDirectory(const std::string& path, std::string& error);
    bool createFile(const std::string& path, const std::string& content, std::string& error);
    bool writeFile(const std::string& path, const std::string& content, std::string& error);
    bool appendFile(const std::string& path, const std::string& content, std::string& error);
    bool remove(const std::string& path, bool recursive, std::string& error);
    bool move(const std::string& source, const std::string& destination, std::string& error);
    bool isWithin(const Directory* possibleChild, const Directory* ancestor) const;
};
#endif
