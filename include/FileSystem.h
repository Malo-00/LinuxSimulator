#ifndef LINUX_SIMULATOR_FILESYSTEM_H
#define LINUX_SIMULATOR_FILESYSTEM_H

#include "Node.h"

#include <memory>
#include <string>
#include <vector>

class FileSystem
{
public:
    FileSystem();
    FileSystem(const FileSystem&) = delete;
    FileSystem& operator=(const FileSystem&) = delete;

    Directory* getCurrentDirectory() const;
    void changeCurrentDirectory(Directory* directory);
    std::string getCurrentAbsolutePath() const;
    std::string getPromptPath() const;
    std::string getAbsolutePath(const Node* node) const;

    Node* resolve(const std::string& path) const;
    Directory* resolveDirectory(const std::string& path) const;
    std::vector<std::string> expandWildcard(const std::string& path) const;

    std::string getEntryName(const Directory* parent, const Node* child) const;
    bool isSameOrDescendant(const Node* possibleDescendant, const Node* ancestor) const;

    static bool hasWildcard(const std::string& path);
    static bool wildcardMatch(const std::string& pattern, const std::string& text);
    static std::string lastComponent(const std::string& path);
    static std::string parentPath(const std::string& path);

private:
    std::shared_ptr<Directory> root_;
    Directory* current_;

    Directory* makeDirectory(Directory* parent, const std::string& name);
    void makeFile(Directory* parent, const std::string& name, const std::string& content);
    void createInitialFileSystem();
};

#endif
