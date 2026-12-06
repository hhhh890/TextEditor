Lab1：C++ 文本编辑器
当前阶段

1. 项目搭建：C++17 + CMake
2. 文本编辑器：append、insert、delete、replace、show
3. 命令模式：Undo / Redo
4. 工作区：多文件管理
5. 持久化：保存与恢复工作区
6. 观察者：日志系统
7. 命令行：Parser + REPL
8. 自动化测试与设计文档

```

└── TextEditor
    ├── CmakeLists.txt
    ├── README.md
    ├── include
    │   ├── command
    │   │   ├── AppendCommand.h
    │   │   ├── DeleteCommand.h
    │   │   ├── HistoryManager.h
    │   │   ├── ICommand.h
    │   │   ├── InsertCommand.h
    │   │   ├── ReplaceCommand.h
    │   │   └── XmlEditCommand.h
    │   ├── core
    │   │   ├── EditorFactory.h
    │   │   ├── IEditor.h
    │   │   ├── ITextEditor.h
    │   │   └── TextEditor.h
    │   ├── decorator
    │   │   ├── EditorDecorator.h
    │   │   └── ModifiedEditorDecorator.h
    │   ├── filesystem
    │   │   ├── Directory.h
    │   │   ├── File.h
    │   │   ├── FileSystemBuilder.h
    │   │   └── FileSystemComponent.h
    │   ├── workspace
    │   │   ├── workspace.h
    │   │   └── workspaceConfig.h
    │   └── xml
    │       ├── IXmlEditor.h
    │       └── XmlEditor.h
    ├── src
    │   ├── command
    │   │   ├── AppendCommand.cpp
    │   │   ├── DeleteCommand.cpp
    │   │   ├── HistoryManager.cpp
    │   │   ├── InsertCommand.cpp
    │   │   ├── ReplaceCommand.cpp
    │   │   └── XmlEditCommand.cpp
    │   ├── core
    │   │   ├── EditorFactory.cpp
    │   │   └── TextEditor.cpp
    │   ├── decorator
    │   │   ├── EditorDecorator.cpp
    │   │   └── ModifiedEditorDecorator.cpp
    │   ├── filesystem
    │   │   ├── Directory.cpp
    │   │   ├── File.cpp
    │   │   └── FileSystemBuilder.cpp
    │   ├── main.cpp
    │   ├── workspace
    │   │   └── workspace.cpp
    │   └── xml
    │       └── XmlEditor.cpp
    ├── tests
    │   └── xml_editor_test.cpp
    └── work
```

```Mermaid

flowchart TB
    CLI["CLI / REPL"]
    Parser["CommandParser"]
    Workspace["Workspace"]
    Editor["TextEditor"]
    Decorator["EditorDecorator"]
    Command["CommandManager"]
    Commands["Edit Commands"]
    Memento["WorkspaceMemento"]
    Observer["EventBus / Observer"]
    Logger["Logger"]

    CLI --> Parser
    Parser --> Workspace
    Workspace --> Decorator
    Decorator --> Editor
    Workspace --> Command
    Command --> Commands
    Workspace --> Memento
    Workspace --> Observer
    Observer --> Logger
    Commands --> Editor


```

ModifiedEditorDecorator：负责跟踪文件是否被修改
TextEditor：负责文本内容的编辑

二、Workspace 需要实现什么？
根据 Lab1 的要求，我们先实现以下核心职责：
功能	说明
多文件管理	保存已经打开的文件及其编辑器
活动文件管理	记录当前正在编辑的文件
打开文件	加载文件并创建编辑器
关闭文件	从工作区移除文件
文件列表	显示所有已打开文件
修改状态	判断文件是否尚未保存
保存文件	将编辑器内容写入磁盘

暂时不做日志、撤销重做、持久化工作区状态。这些会在后续模块实现。

## XML 编辑器扩展

- `IEditor` 定义文本/XML 编辑器共同的加载、保存、显示和修改状态接口。
- `ITextEditor` 与 `IXmlEditor` 分别定义文件类型专属操作；`TextEditor` 和 `XmlEditor` 是并列实现。
- `EditorFactory` 根据 `.txt` / `.xml` 扩展名创建对应编辑器。
- `XmlEditor` 使用元素树和 `id -> element` 索引；XML 修改通过 `ICommand` 历史支持撤销/重做。

XML 命令：`insert-before`、`append-child`、`edit-id`、`edit-text`、`delete <elementId>`、`xml-tree`。XML 编辑器支持实验要求的基础元素、双引号属性、唯一且非空的 `id` 和基本实体转义；注释、自闭合元素及混合内容不在当前解析范围内。拼写检查和编辑时长统计尚未接入。

运行：
```
cmake -S . -B build-vs18 -G "Visual Studio 18 2026" -A x64
cmake --build build-vs18 --config Debug
.\build-vs18\Debug\TextEditor.exe
```