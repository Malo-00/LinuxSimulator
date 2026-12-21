# نمودار کلاس‌ها (UML)

```mermaid
classDiagram
    class Node {
        <<abstract>>
        -Directory* parent_
        +isDirectory() bool
        +getSize() size_t
        +getParent() Directory*
        +setParent(Directory*) void
    }

    class File {
        -string content_
        +isDirectory() bool
        +getSize() size_t
        +getContent() string
        +appendContent(string) void
    }

    class Directory {
        -map~string, shared_ptr<Node>~ children_
        +isDirectory() bool
        +getSize() size_t
        +getChildren() ChildMap
        +findChild(string) shared_ptr~Node~
        +addChild(string, shared_ptr~Node~) bool
        +removeChild(string) shared_ptr~Node~
    }

    class FileSystem {
        -shared_ptr~Directory~ root_
        -Directory* current_
        +resolve(string) Node*
        +resolveDirectory(string) Directory*
        +getAbsolutePath(Node*) string
        +getPromptPath() string
        +expandWildcard(string) vector~string~
    }

    class Command {
        <<abstract>>
        +execute(arguments, context) bool
        +description() string
    }

    class Shell {
        -FileSystem fileSystem_
        -istream input_
        -ostream output_
        -ostream error_
        -map~string, unique_ptr~Command~~ commands_
        +run() void
    }

    class CommandContext {
        +FileSystem& fileSystem
        +istream& input
        +ostream& output
        +ostream& error
    }

    class PwdCommand
    class CdCommand
    class LsCommand
    class FileCommand
    class MvCommand
    class NanoCommand
    class ExitCommand
    class BigDashTreeCommand
    class BigDashStatsCommand

    Node <|-- File
    Node <|-- Directory
    Command <|-- PwdCommand
    Command <|-- CdCommand
    Command <|-- LsCommand
    Command <|-- FileCommand
    Command <|-- MvCommand
    Command <|-- NanoCommand
    Command <|-- ExitCommand
    Command <|-- BigDashTreeCommand
    Command <|-- BigDashStatsCommand
    Directory "1" o-- "0..*" Node : shared_ptr children
    Node "0..*" --> "0..1" Directory : non-owning parent pointer
    FileSystem --> Directory : owns root
    Shell *-- FileSystem
    Shell *-- Command : command registry
    Shell ..> CommandContext : creates per command
    CommandContext --> FileSystem
```

نکته: همهٔ داده‌های عضو در کلاس‌های اصلی `private` هستند. متدهای `isDirectory` و `getSize` در `Node` مجازی خالص‌اند تا `File` و `Directory` رفتار خودشان را ارائه دهند. دستورها نیز از `Command` انتزاعی ارث می‌برند.
