Lab1：C++ 文本编辑器

C++17 · CMake · 命令行 + ImGui 图形界面 · 命令模式撤销重做 · UTF-8

![编辑器截图](docs/screenshot.png)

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
    ├── CMakeLists.txt
    ├── README.md
    ├── docs
    │   ├── demo.txt
    │   └── screenshot.png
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
    │   │   └── ReadOnlyEditorDecorator.h
    │   ├── encoding
    │   │   └── TextCodec.h
    │   ├── filesystem
    │   │   ├── Directory.h
    │   │   ├── File.h
    │   │   ├── FileSystemBuilder.h
    │   │   └── FileSystemComponent.h
    │   ├── gui
    │   │   ├── EditorPane.h
    │   │   ├── EditorSession.h
    │   │   └── Screenshot.h
    │   ├── view
    │   │   └── ITextView.h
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
    │   │   └── ReadOnlyEditorDecorator.cpp
    │   ├── encoding
    │   │   └── TextCodec.cpp
    │   ├── filesystem
    │   │   ├── Directory.cpp
    │   │   ├── File.cpp
    │   │   └── FileSystemBuilder.cpp
    │   ├── gui
    │   │   ├── EditorPane.cpp
    │   │   ├── EditorSession.cpp
    │   │   ├── EditorSessionInput.cpp
    │   │   ├── Screenshot.cpp
    │   │   └── main_gui.cpp
    │   ├── main.cpp
    │   ├── workspace
    │   │   └── workspace.cpp
    │   └── xml
    │       └── XmlEditor.cpp
    ├── tests
    │   ├── editor_session_test.cpp
    │   ├── encoding_test.cpp
    │   ├── text_editor_test.cpp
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

ReadOnlyEditorDecorator：只读模式。拦截全部写操作与保存，读操作原样转发。这是装饰器的正当用法——客户端只认 `ITextEditor`，不按模式分支，行为由包装动态添加。

修改状态（`isModified`）由编辑器自身维护，不再由装饰器另存一份，避免两处状态不同步。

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

### 只读模式

`readonly <path>` 以只读方式打开 `.txt` 文件：全部写操作与 `save` 都被拒绝，读操作照常。同一文件若已经以另一种模式打开，再次打开会明确报错，需要先 `close`。`.xml` 暂不支持只读打开。

保存改为"先写 `.tmp` 再改名"：任何写入失败（含只读拒绝）都不会破坏原文件。

## 编码与换行

内存中的文档字节统一为 **UTF-8**，这样上层（编辑器、命令层、将来的 GUI 渲染）只需要面对一种编码。

- **源码**统一 UTF-8，MSVC 用 `/utf-8` 编译（见 `CMakeLists.txt`）。不允许再出现 GBK 源文件。
- **读入**由 `src/encoding/TextCodec.cpp` 归一：去掉 UTF-8 BOM；已是合法 UTF-8 的原样使用；否则在 Windows 上按系统代码页（CP936）转码；无法识别时报错，而不是静默写坏。
- **写出**一律 UTF-8 无 BOM；XML 声明同步写 `encoding="UTF-8"`。
- **换行**：读取走文本模式，内存中统一为 LF，因此 CRLF 文件保存后会变成 LF。
- **控制台**：Windows 上启动时调用 `SetConsoleCP` / `SetConsoleOutputCP` 切到 UTF-8，否则中文输出乱码。

已知限制：UTF-16 及其它编码不在识别范围内；GBK 中恰好构成合法 UTF-8 的字节序列会被误判为 UTF-8（概率极低）。

## 图形界面（ImGui）

第二个前端 `TextEditorGui`，用 Dear ImGui + GLFW + OpenGL3 渲染。依赖由 CMake `FetchContent` 自动拉取，无需手工安装；`-DTEXTEDITOR_BUILD_GUI=OFF` 可跳过。

```
cmake -S . -B build-vs18 -G "Visual Studio 18 2026" -A x64
cmake --build build-vs18 --config Debug
.\build-vs18\Debug\TextEditorGui.exe "<文件绝对路径>"
```

可编辑：输入文字、删除、换行、撤销重做全部走命令层，和命令行前端用的是同一套 `ICommand` + `HistoryManager`。

| 按键 | 作用 |
| --- | --- |
| 字符输入 / Enter | 插入（经 `InsertCommand`） |
| Backspace / Delete | 删除一个码点，跨行时合并行 |
| ← → ↑ ↓ / Home / End | 移动光标（按码点步进，中文不会被劈成半个） |
| PageUp / PageDown | 翻页 |
| Ctrl+Z / Ctrl+Y | 撤销 / 重做 |
| Ctrl+S | 保存 |
| 鼠标左键 | 点击定位光标 |

实现要点：

- 渲染只依赖 `ITextView`（`lineCount()` + `line(i)`），拿不到缓冲区容器，因此渲染层无法改坏文档。
- 编辑操作在 `EditorSession` 里，**不依赖 ImGui**；`EditorSessionInput.cpp` 才负责读键盘。因此光标移动、中文删除、跨行合并、撤销这些行为可以用 `EditorSessionTests` 在无窗口环境下测试。
- 中文字形按**文档实际用到的码点**构建字体图集（`documentCodePoints`），而不是加载全部两万多个 CJK 字形；不这样做 `辑` 这类字会显示成问号。
- `--frames N`：渲染 N 帧后退出，用于无头冒烟测试。
- `--screenshot out.bmp`：最后一帧回读帧缓冲写成 BMP，配合 `--frames` 使用。README 顶部那张图就是 `docs/demo.txt` 这样生成的。

注：相对路径按 `work/` 目录解析（`WorkspaceConfig`），要打开任意位置的文件请传绝对路径。

运行：
```
cmake -S . -B build-vs18 -G "Visual Studio 18 2026" -A x64
cmake --build build-vs18 --config Debug
.\build-vs18\Debug\TextEditor.exe
```