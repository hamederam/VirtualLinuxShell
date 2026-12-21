#ifndef NODE_H
#define NODE_H
#include <cstddef>
#include <string>
#include <utility>

class Directory;

class Node {
protected:
    std::string name_;
    Directory* parent_;
public:
    explicit Node(std::string name, Directory* parent = nullptr)
        : name_(std::move(name)), parent_(parent) {}
    virtual ~Node() = default;
    const std::string& name() const { return name_; }
    Directory* parent() const { return parent_; }
    void setParent(Directory* p) { parent_ = p; }
    void setName(const std::string& n) { name_ = n; }
    virtual bool isDirectory() const = 0;
    virtual std::size_t size() const = 0;
};
#endif
