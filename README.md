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
    │   │   └── XmlEditCommands.h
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
    │   │   └── XmlEditCommands.cpp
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

流程图中的 `CommandParser`、`CommandManager`、`WorkspaceMemento`、`EventBus / Observer`、`Logger` 属于规划中的模块，当前实现尚未包含。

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

暂时不做日志和持久化工作区状态。撤销重做已由命令模式提供。

## XML 编辑器扩展

- `IEditor` 定义文本/XML 编辑器共同的加载、保存、显示和修改状态接口。
- `ITextEditor` 与 `IXmlEditor` 分别定义文件类型专属操作；`TextEditor` 和 `XmlEditor` 是并列实现。
- `EditorFactory` 根据 `.txt` / `.xml` 扩展名创建对应编辑器。
- `XmlEditor` 使用元素树和 `id -> element` 索引；XML 修改通过 `ICommand` 历史支持撤销/重做。

### 可逆命令：撤销不带文档快照

每个 XML 命令只记录自身的逆数据，撤销代价与被编辑的部分成正比，与文档总大小无关：

| 命令 | 逆数据 | 撤销动作 |
| --- | --- | --- |
| `XmlInsertBeforeCommand` / `XmlAppendChildCommand` | 新节点 id | `detachElement(newId)` |
| `XmlEditTextCommand` | 该节点的旧文本 | `editText(id, oldText)` |
| `XmlEditIdCommand` | 旧 id | `editId(newId, oldId)` |
| `XmlDeleteCommand` | `DetachedNode{parentId, index, fragment}` | `reattach(node)` 放回原位置 |

为此 `IXmlEditor` 额外提供 `textOf`、`detachElement`、`reattach` 三个读/逆原语；`detachElement` 只序列化被摘下的那棵子树。每个命令还会恢复执行前的 `modified` 标志，因此撤销回保存点时文档重新变为"未修改"。

XML 命令：`insert-before`、`append-child`、`edit-id`、`edit-text`、`delete <elementId>`、`xml-tree`。XML 编辑器支持实验要求的基础元素、双引号属性、唯一且非空的 `id` 和基本实体转义；注释、自闭合元素及混合内容不在当前解析范围内。拼写检查和编辑时长统计尚未接入。

运行：
```
cmake -S . -B build-vs18 -G "Visual Studio 18 2026" -A x64
cmake --build build-vs18 --config Debug
.\build-vs18\Debug\TextEditor.exe
```