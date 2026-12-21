#include "FileSystem.h"
#include "Errors.h"

#include <algorithm>
#include <cctype>
#include <sstream>

namespace
{
std::vector<std::string> splitPath(const std::string& path)
{
    std::vector<std::string> parts;
    std::string part;
    std::istringstream input(path);

    while (std::getline(input, part, '/'))
    {
        if (!part.empty())
        {
            parts.push_back(part);
        }
    }

    return parts;
}

bool matchFrom(const std::string& pattern, const std::string& text,
               std::size_t patternIndex, std::size_t textIndex)
{
    if (patternIndex == pattern.size())
    {
        return textIndex == text.size();
    }

    const char current = pattern[patternIndex];

    if (current == '*')
    {
        if (matchFrom(pattern, text, patternIndex + 1, textIndex))
        {
            return true;
        }

        return textIndex < text.size() &&
               matchFrom(pattern, text, patternIndex, textIndex + 1);
    }

    if (textIndex == text.size())
    {
        return false;
    }

    if (current == '?')
    {
        return matchFrom(pattern, text, patternIndex + 1, textIndex + 1);
    }

    if (current == '[')
    {
        const std::size_t closing = pattern.find(']', patternIndex + 1);
        if (closing != std::string::npos)
        {
            std::size_t first = patternIndex + 1;
            bool negate = false;
            if (first < closing && pattern[first] == '!')
            {
                negate = true;
                ++first;
            }

            bool found = false;
            for (std::size_t i = first; i < closing; ++i)
            {
                if (pattern[i] == text[textIndex])
                {
                    found = true;
                    break;
                }
            }

            const bool accepted = negate ? !found : found;
            return accepted && matchFrom(pattern, text, closing + 1, textIndex + 1);
        }
    }

    return current == text[textIndex] &&
           matchFrom(pattern, text, patternIndex + 1, textIndex + 1);
}

}

FileSystem::FileSystem()
    : root_(std::make_shared<Directory>()), current_(nullptr)
{
    createInitialFileSystem();
    current_ = dynamic_cast<Directory*>(resolve("/home/ali"));
}

Directory* FileSystem::getCurrentDirectory() const
{
    return current_;
}

void FileSystem::changeCurrentDirectory(Directory* directory)
{
    if (directory != nullptr)
    {
        current_ = directory;
    }
}

std::string FileSystem::getCurrentAbsolutePath() const
{
    return getAbsolutePath(current_);
}

std::string FileSystem::getPromptPath() const
{
    const std::string home = "/home/ali";
    const std::string currentPath = getCurrentAbsolutePath();

    if (currentPath == home)
    {
        return "~";
    }
    if (currentPath.size() > home.size() &&
        currentPath.compare(0, home.size(), home) == 0 &&
        currentPath[home.size()] == '/')
    {
        return "~" + currentPath.substr(home.size());
    }
    return currentPath;
}

std::string FileSystem::getAbsolutePath(const Node* node) const
{
    if (node == nullptr || node == root_.get())
    {
        return "/";
    }

    std::vector<std::string> names;
    const Node* current = node;

    while (current != nullptr && current != root_.get())
    {
        const Directory* parent = current->getParent();
        if (parent == nullptr)
        {
            break;
        }

        const std::string name = getEntryName(parent, current);
        if (name.empty())
        {
            break;
        }
        names.push_back(name);
        current = parent;
    }

    std::string result;
    for (std::vector<std::string>::reverse_iterator it = names.rbegin();
         it != names.rend(); ++it)
    {
        result += "/" + *it;
    }

    return result.empty() ? "/" : result;
}

Node* FileSystem::resolve(const std::string& path) const
{
    Node* current = nullptr;
    if (!path.empty() && path[0] == '/')
    {
        current = root_.get();
    }
    else
    {
        current = current_;
    }

    const std::vector<std::string> parts = splitPath(path);
    for (std::size_t i = 0; i < parts.size(); ++i)
    {
        const std::string& part = parts[i];

        // Every path component (including "." and "..") is interpreted
        // from a directory. A file cannot be an intermediate component.
        Directory* directory = dynamic_cast<Directory*>(current);
        if (directory == nullptr)
        {
            throw PathException(PathErrorKind::NotDirectory, path);
        }

        if (part == ".")
        {
            continue;
        }
        if (part == "..")
        {
            if (current != root_.get() && current->getParent() != nullptr)
            {
                current = current->getParent();
            }
            continue;
        }

        std::shared_ptr<Node> child = directory->findChild(part);
        if (!child)
        {
            throw PathException(PathErrorKind::NoSuchFile, path);
        }
        current = child.get();
    }

    return current;
}

Directory* FileSystem::resolveDirectory(const std::string& path) const
{
    Node* node = resolve(path);
    Directory* directory = dynamic_cast<Directory*>(node);
    if (directory == nullptr)
    {
        throw PathException(PathErrorKind::NotDirectory, path);
    }
    return directory;
}

std::vector<std::string> FileSystem::expandWildcard(const std::string& path) const
{
    const std::string pattern = lastComponent(path);
    if (!hasWildcard(pattern))
    {
        return std::vector<std::string>();
    }

    const std::string directoryPath = parentPath(path);
    Directory* directory = nullptr;
    try
    {
        directory = resolveDirectory(directoryPath);
    }
    catch (const PathException&)
    {
        return std::vector<std::string>();
    }

    // Keep the exact directory prefix typed by the user. For example,
    // "./*.txt" expands to "./name.txt", while "*.txt" stays "name.txt".
    const std::size_t slash = path.rfind('/');
    const std::string prefix = slash == std::string::npos
                                   ? std::string()
                                   : path.substr(0, slash + 1);

    std::vector<std::string> matches;
    const Directory::ChildMap& children = directory->getChildren();
    for (Directory::ChildMap::const_iterator it = children.begin();
         it != children.end(); ++it)
    {
        const std::string& name = it->first;
        if (!name.empty() && name[0] == '.' &&
            (pattern.empty() || pattern[0] != '.'))
        {
            continue;
        }

        if (wildcardMatch(pattern, name))
        {
            matches.push_back(prefix + name);
        }
    }

    return matches;
}

std::string FileSystem::getEntryName(const Directory* parent, const Node* child) const
{
    if (parent == nullptr || child == nullptr)
    {
        return std::string();
    }

    const Directory::ChildMap& children = parent->getChildren();
    for (Directory::ChildMap::const_iterator it = children.begin();
         it != children.end(); ++it)
    {
        if (it->second.get() == child)
        {
            return it->first;
        }
    }
    return std::string();
}

bool FileSystem::isSameOrDescendant(const Node* possibleDescendant,
                                   const Node* ancestor) const
{
    const Node* current = possibleDescendant;
    while (current != nullptr)
    {
        if (current == ancestor)
        {
            return true;
        }
        current = current->getParent();
    }
    return false;
}

bool FileSystem::hasWildcard(const std::string& path)
{
    const std::string name = lastComponent(path);
    return name.find('*') != std::string::npos ||
           name.find('?') != std::string::npos ||
           name.find('[') != std::string::npos;
}

bool FileSystem::wildcardMatch(const std::string& pattern, const std::string& text)
{
    return matchFrom(pattern, text, 0, 0);
}

std::string FileSystem::lastComponent(const std::string& path)
{
    std::size_t end = path.size();
    while (end > 0 && path[end - 1] == '/')
    {
        --end;
    }
    if (end == 0)
    {
        return std::string();
    }

    const std::size_t slash = path.rfind('/', end - 1);
    if (slash == std::string::npos)
    {
        return path.substr(0, end);
    }
    return path.substr(slash + 1, end - slash - 1);
}

std::string FileSystem::parentPath(const std::string& path)
{
    std::size_t end = path.size();
    while (end > 0 && path[end - 1] == '/')
    {
        --end;
    }
    if (end == 0)
    {
        return "/";
    }

    const std::size_t slash = path.rfind('/', end - 1);
    if (slash == std::string::npos)
    {
        return ".";
    }
    if (slash == 0)
    {
        return "/";
    }
    return path.substr(0, slash);
}

Directory* FileSystem::makeDirectory(Directory* parent, const std::string& name)
{
    std::shared_ptr<Directory> directory = std::make_shared<Directory>(parent);
    parent->addChild(name, directory);
    return directory.get();
}

void FileSystem::makeFile(Directory* parent, const std::string& name,
                          const std::string& content)
{
    std::shared_ptr<File> file = std::make_shared<File>(content, parent);
    parent->addChild(name, file);
}

void FileSystem::createInitialFileSystem()
{
    Directory* root = root_.get();
    Directory* bin = makeDirectory(root, "bin");
    (void)bin;

    Directory* etc = makeDirectory(root, "etc");
    makeFile(etc, "fstab", "/dev/sda1 / ext4 defaults 0 1\n");
    makeFile(etc, "hosts", "127.0.0.1 localhost\n");
    makeFile(etc, "passwd", "root:x:0:0\nali:x:1000:1000\n");

    Directory* home = makeDirectory(root, "home");
    Directory* ali = makeDirectory(home, "ali");
    makeFile(ali, ".bashrc", "# bashrc\n");
    makeDirectory(ali, "Desktop");

    Directory* documents = makeDirectory(ali, "Documents");
    makeFile(documents, "main.cpp", "int main() {\n    return 0;\n}\n");
    makeFile(documents, "notes.txt", "line 1\nline 2\nline 3\n");
    makeFile(documents, "students.csv",
             "Name,Age,City\nAli,20,Tehran\nSara,22,Shiraz\nAmir,19,Tabriz\n");

    makeDirectory(ali, "Downloads");
    makeDirectory(ali, "Pictures");
    Directory* lab = makeDirectory(ali, "lab");
    makeFile(lab, ".hidden", std::string());
    makeFile(lab, "Zed.txt", std::string());
    makeFile(lab, "a.txt", std::string());
    makeFile(lab, "ad12.py", std::string());
    makeFile(lab, "b.txt", std::string());
    makeFile(lab, "bg9x.py", std::string());
    makeFile(lab, "main.cpp", std::string());
    makeFile(lab, "name01.txt", std::string());
    makeFile(lab, "name02.py", std::string());
    makeFile(lab, "nameab.py", std::string());
    makeFile(lab, "notes.txt", std::string());
    Directory* labSrc = makeDirectory(lab, "src");
    makeFile(labSrc, "x.py", std::string());

    Directory* milad = makeDirectory(home, "milad");
    makeDirectory(milad, "Downloads");
    Directory* reza = makeDirectory(home, "reza");
    makeDirectory(reza, "Downloads");

    Directory* rootUser = makeDirectory(root, "root");
    makeDirectory(rootUser, "Downloads");
    makeDirectory(root, "tmp");
    Directory* usr = makeDirectory(root, "usr");
    makeDirectory(usr, "bin");
    Directory* var = makeDirectory(root, "var");
    makeDirectory(var, "log");
}
