#ifndef LINUX_SIMULATOR_NODE_H
#define LINUX_SIMULATOR_NODE_H

#include <cstddef>
#include <map>
#include <memory>
#include <string>

class Directory;

class Node
{
public:
    explicit Node(Directory* parent = nullptr);
    virtual ~Node();

    virtual bool isDirectory() const = 0;
    virtual std::size_t getSize() const = 0;

    Directory* getParent() const;
    void setParent(Directory* parent);

    Node(const Node&) = delete;
    Node& operator=(const Node&) = delete;

private:
    Directory* parent_;
};

class File : public Node
{
public:
    explicit File(const std::string& content = std::string(), Directory* parent = nullptr);

    bool isDirectory() const override;
    std::size_t getSize() const override;

    const std::string& getContent() const;
    void appendContent(const std::string& text);

private:
    std::string content_;
};

class Directory : public Node
{
public:
    typedef std::map<std::string, std::shared_ptr<Node> > ChildMap;

    explicit Directory(Directory* parent = nullptr);

    bool isDirectory() const override;
    std::size_t getSize() const override;

    const ChildMap& getChildren() const;
    std::shared_ptr<Node> findChild(const std::string& name) const;
    bool addChild(const std::string& name, const std::shared_ptr<Node>& child);
    std::shared_ptr<Node> removeChild(const std::string& name);

private:
    ChildMap children_;
};

#endif
