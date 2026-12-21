#ifndef LINUX_SIMULATOR_ERRORS_H
#define LINUX_SIMULATOR_ERRORS_H

#include <stdexcept>
#include <string>

enum class PathErrorKind
{
    NoSuchFile,
    NotDirectory
};

class PathException : public std::runtime_error
{
public:
    PathException(PathErrorKind kind, const std::string& path)
        : std::runtime_error(path), kind_(kind)
    {
    }

    PathErrorKind kind() const
    {
        return kind_;
    }

private:
    PathErrorKind kind_;
};

class ShellError : public std::runtime_error
{
public:
    explicit ShellError(const std::string& message)
        : std::runtime_error(message)
    {
    }
};

#endif
