#ifndef FILE_H
#define FILE_H
#include "Node.h"
#include <string>

class File : public Node {
    std::string content_;
public:
    explicit File(const std::string& name, Directory* parent = nullptr,
                  const std::string& content = "")
        : Node(name, parent), content_(content) {}
    bool isDirectory() const override { return false; }
    std::size_t size() const override { return content_.size(); }
    const std::string& content() const { return content_; }
    void write(const std::string& text) { content_ = text; }
    void append(const std::string& text) { content_ += text; }
};
#endif
