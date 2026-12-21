#include "FileSystem.h"
#include <sstream>
#include <algorithm>

std::vector<std::string> FileSystem::split(const std::string& path) {
    std::vector<std::string> parts;
    std::stringstream ss(path);
    std::string part;
    while (std::getline(ss, part, '/')) if (!part.empty()) parts.push_back(part);
    return parts;
}
std::string FileSystem::expandHome(const std::string& path) const {
    if (path == "~") return "/home/ali";
    if (path.size() >= 2 && path[0] == '~' && path[1] == '/')
        return "/home/ali" + path.substr(1);
    return path;
}
FileSystem::FileSystem() : root_(new Directory("/")), cwd_(nullptr) {
    root_->add(std::unique_ptr<Node>(new Directory("home")));
    root_->add(std::unique_ptr<Node>(new Directory("bin")));
    root_->add(std::unique_ptr<Node>(new Directory("etc")));
    root_->add(std::unique_ptr<Node>(new Directory("tmp")));
    Directory* home = static_cast<Directory*>(root_->find("home"));
    home->add(std::unique_ptr<Node>(new Directory("ali")));
    Directory* ali = static_cast<Directory*>(home->find("ali"));
    ali->add(std::unique_ptr<Node>(new Directory("Documents")));
    ali->add(std::unique_ptr<Node>(new Directory("Pictures")));
    ali->add(std::unique_ptr<Node>(new File("notes.txt", nullptr, "Welcome to the virtual Linux shell!\n")));
    cwd_ = ali;
}
std::string FileSystem::pwd() const {
    if (cwd_ == root_.get()) return "/";
    std::vector<std::string> names;
    for (const Node* n = cwd_; n && n != root_.get(); n = n->parent()) names.push_back(n->name());
    std::string result;
    for (auto it = names.rbegin(); it != names.rend(); ++it) result += "/" + *it;
    return result.empty() ? "/" : result;
}
Node* FileSystem::resolve(const std::string& rawPath) const {
    if (rawPath.empty()) return cwd_;
    std::string path = expandHome(rawPath);
    Node* current = (!path.empty() && path[0] == '/') ? static_cast<Node*>(root_.get()) : static_cast<Node*>(cwd_);
    for (const std::string& part : split(path)) {
        if (part == ".") continue;
        if (part == "..") {
            if (current != root_.get() && current->parent()) current = current->parent();
            continue;
        }
        if (!current->isDirectory()) return nullptr;
        current = static_cast<Directory*>(current)->find(part);
        if (!current) return nullptr;
    }
    return current;
}
Directory* FileSystem::resolveDirectory(const std::string& path) const {
    Node* n = resolve(path);
    return n && n->isDirectory() ? static_cast<Directory*>(n) : nullptr;
}
bool FileSystem::changeDirectory(const std::string& path, std::string& error) {
    Node* n = resolve(path);
    if (!n) { error = "cd: no such directory: " + path; return false; }
    if (!n->isDirectory()) { error = "cd: not a directory: " + path; return false; }
    cwd_ = static_cast<Directory*>(n); return true;
}
static bool splitParent(const std::string& raw, std::string& parent, std::string& name) {
    if (raw.empty() || raw == "/" || raw == "~") return false;
    std::string p = raw;
    while (p.size() > 1 && p.back() == '/') p.pop_back();
    std::size_t pos = p.find_last_of('/');
    if (pos == std::string::npos) { parent = "."; name = p; }
    else { parent = pos == 0 ? "/" : p.substr(0, pos); name = p.substr(pos + 1); }
    return !name.empty() && name != "." && name != "..";
}
bool FileSystem::createDirectory(const std::string& path, std::string& error) {
    std::string parentPath, name;
    if (!splitParent(path, parentPath, name)) { error = "mkdir: invalid path"; return false; }
    Directory* parent = resolveDirectory(parentPath);
    if (!parent) { error = "mkdir: parent directory does not exist"; return false; }
    if (parent->find(name)) { error = "mkdir: already exists: " + name; return false; }
    return parent->add(std::unique_ptr<Node>(new Directory(name)));
}
bool FileSystem::createFile(const std::string& path, const std::string& content, std::string& error) {
    std::string parentPath, name;
    if (!splitParent(path, parentPath, name)) { error = "file: invalid path"; return false; }
    Directory* parent = resolveDirectory(parentPath);
    if (!parent) { error = "file: parent directory does not exist"; return false; }
    if (parent->find(name)) { error = "file: already exists: " + name; return false; }
    return parent->add(std::unique_ptr<Node>(new File(name, nullptr, content)));
}
bool FileSystem::writeFile(const std::string& path, const std::string& content, std::string& error) {
    Node* n = resolve(path);
    if (!n) { error = "nano: file not found: " + path; return false; }
    if (n->isDirectory()) { error = "nano: is a directory: " + path; return false; }
    static_cast<File*>(n)->write(content); return true;
}
bool FileSystem::appendFile(const std::string& path, const std::string& content, std::string& error) {
    Node* n = resolve(path);
    if (!n) { error = "file: file not found: " + path; return false; }
    if (n->isDirectory()) { error = "file: is a directory: " + path; return false; }
    static_cast<File*>(n)->append(content); return true;
}
bool FileSystem::isWithin(const Directory* child, const Directory* ancestor) const {
    for (const Node* n = child; n; n = n->parent()) if (n == ancestor) return true;
    return false;
}
bool FileSystem::remove(const std::string& path, bool recursive, std::string& error) {
    Node* n = resolve(path);
    if (!n) { error = "rm: no such file or directory: " + path; return false; }
    if (n == root_.get()) { error = "rm: cannot remove root"; return false; }
    if (n->isDirectory()) {
        Directory* d = static_cast<Directory*>(n);
        if (!d->children().empty() && !recursive) { error = "rm: directory not empty (use -r)"; return false; }
        if (isWithin(cwd_, d)) { error = "rm: cannot remove the current directory or its parent"; return false; }
    }
    Directory* parent = n->parent();
    parent->take(n->name());
    return true;
}
bool FileSystem::move(const std::string& source, const std::string& destination, std::string& error) {
    Node* src = resolve(source);
    if (!src) { error = "mv: source not found: " + source; return false; }
    if (src == root_.get()) { error = "mv: cannot move root"; return false; }
    std::string destParentPath, destName;
    Node* destNode = resolve(destination);
    Directory* destParent = nullptr;
    if (destNode && destNode->isDirectory()) { destParent = static_cast<Directory*>(destNode); destName = src->name(); }
    else {
        if (!splitParent(destination, destParentPath, destName)) { error = "mv: invalid destination"; return false; }
        destParent = resolveDirectory(destParentPath);
    }
    if (!destParent) { error = "mv: destination directory does not exist"; return false; }
    if (destParent->find(destName)) { error = "mv: destination already exists: " + destName; return false; }
    if (src->isDirectory() && isWithin(destParent, static_cast<Directory*>(src))) {
        error = "mv: cannot move a directory into itself"; return false;
    }
    Directory* oldParent = src->parent();
    std::unique_ptr<Node> owned = oldParent->take(src->name());
    owned->setName(destName);
    if (!destParent->add(std::move(owned))) { error = "mv: operation failed"; return false; }
    return true;
}
