#include "Node.h"

Node::Node(Directory* parent)
    : parent_(parent)
{
}

Node::~Node()
{
}

Directory* Node::getParent() const
{
    return parent_;
}

void Node::setParent(Directory* parent)
{
    parent_ = parent;
}

File::File(const std::string& content, Directory* parent)
    : Node(parent), content_(content)
{
}

bool File::isDirectory() const
{
    return false;
}

std::size_t File::getSize() const
{
    return content_.size();
}

const std::string& File::getContent() const
{
    return content_;
}

void File::appendContent(const std::string& text)
{
    content_ += text;
}

Directory::Directory(Directory* parent)
    : Node(parent)
{
}

bool Directory::isDirectory() const
{
    return true;
}

std::size_t Directory::getSize() const
{
    return 4096;
}

const Directory::ChildMap& Directory::getChildren() const
{
    return children_;
}

std::shared_ptr<Node> Directory::findChild(const std::string& name) const
{
    ChildMap::const_iterator it = children_.find(name);
    if (it == children_.end())
    {
        return std::shared_ptr<Node>();
    }
    return it->second;
}

bool Directory::addChild(const std::string& name, const std::shared_ptr<Node>& child)
{
    if (name.empty() || !child || children_.find(name) != children_.end())
    {
        return false;
    }

    children_[name] = child;
    child->setParent(this);
    return true;
}

std::shared_ptr<Node> Directory::removeChild(const std::string& name)
{
    ChildMap::iterator it = children_.find(name);
    if (it == children_.end())
    {
        return std::shared_ptr<Node>();
    }

    std::shared_ptr<Node> removed = it->second;
    children_.erase(it);
    removed->setParent(nullptr);
    return removed;
}
