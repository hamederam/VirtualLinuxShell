#ifndef DIRECTORY_H
#define DIRECTORY_H
#include "Node.h"
#include <map>
#include <memory>
#include <string>

class Directory : public Node {
    std::map<std::string, std::unique_ptr<Node>> children_;
public:
    explicit Directory(const std::string& name, Directory* parent = nullptr)
        : Node(name, parent) {}
    bool isDirectory() const override { return true; }
    std::size_t size() const override { return 4096; }
    Node* find(const std::string& name) const {
        auto it = children_.find(name);
        return it == children_.end() ? nullptr : it->second.get();
    }
    bool add(std::unique_ptr<Node> node) {
        if (!node || children_.count(node->name())) return false;
        node->setParent(this);
        children_.emplace(node->name(), std::move(node));
        return true;
    }
    std::unique_ptr<Node> take(const std::string& name) {
        auto it = children_.find(name);
        if (it == children_.end()) return nullptr;
        std::unique_ptr<Node> result = std::move(it->second);
        children_.erase(it);
        result->setParent(nullptr);
        return result;
    }
    const std::map<std::string, std::unique_ptr<Node>>& children() const {
        return children_;
    }
};
#endif
