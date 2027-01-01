# AMB 命名与代码书写规范

适用于 AMB 自有代码。第三方代码遵循上游规范。下文中的类型和函数仅用于说明写法。

## C++ 标准

AMB 使用 **C++23**。无论是仅提供头文件还是构建静态库，链接 `amb::amb` 的 CMake 目标都会继承最低 C++23 的要求。

## C++ 命名

| 对象 | 规则 | 示例 |
| --- | --- | --- |
| 命名空间 | 小驼峰，根命名空间为 `amb` | `amb`、`eventUtils` |
| 类、结构体、类型别名、枚举成员 | 大驼峰 | `Bus`、`Event`、`EventId`、`Active` |
| 接口 | `I` + 大驼峰，在 `class` 上方添加 `// interface` | `IListener` |
| 枚举类型 | `E` + 大驼峰 | `EEventState` |
| 模板类型参数 | `T` 前缀 | `TEvent` |
| 非类型模板参数 | 无前缀 | `template<typename TEvent, size_t size>` |
| 函数、方法、参数、局部变量 | 小驼峰 | `registerEvent()`、`eventId` |
| 布尔查询 | `is` 或 `has` 前缀 | `isEmpty()`、`hasEvent()` |
| 公开数据成员 | 大驼峰 | `EventCount` |
| 私有、受保护数据成员 | 小驼峰 + `_` 后缀 | `bindings_`、`handler_` |
| 静态数据成员 | 小写 `s` + 大驼峰 | `sInstance` |
| 全局变量 | 小写 `g` + 大驼峰 | `gEventCount` |
| 常量 | 小写 `k` + 大驼峰 | `kInvalidId` |
| 宏 | 全大写，以下划线分词 | `AMB_VERSION_MAJOR` |

核心类 `Bus`、`IEvent` 和 `Event` 位于 `amb`。`Bus` 定义在 [`bus.h`](../amb/bus.h) 中，发送方法命名为 `emit()`。

[`types.hpp`](../amb/types.hpp) 在 `amb::type` 中定义公开数据类 `Payload`、`Result` 和 `Message`。`Payload` 和 `Result` 私有继承内部基类 `amb::detail::IContent`。对外接口使用具体的数据类型。

仅当文件中的声明与定义全部属于同一个嵌套命名空间时，才使用 `namespace amb::detail` 这样的简写。其他情况逐层展开。

## 目录与文件

项目全称为 Application Message Bus，简称 AMB。仓库、CMake 工程和库目标使用 `amb`。其他项目通过 CMake 目标 `amb::amb` 引用库。

| 目录 | 用途 |
| --- | --- |
| `amb/` | 库的头文件和实现文件 |
| `examples/` | 使用示例 |
| `tests/` | 自动化测试 |
| `doc/` | 项目文档 |

- 源码目录按职责命名。新目录优先使用单数名词，全部小写，多词以下划线分隔。
- 文件名尽量简短，通常取自主要类型的名称，使用小写字母和下划线。同一主要类型的声明与实现使用相同的文件名主干，例如 `bus.h` 和 `bus.cpp`、`event_registry.h` 和 `event_registry.cpp`。
- 定义接口类或类模板的头文件使用 `.hpp`，其余头文件使用 `.h`。单纯继承其他类或定义函数模板（包括成员函数模板）不影响后缀选择。
- **每个文件定义一个类是个人习惯。** 同一个文件可以定义多个类，按职责和阅读便利性决定是否拆分。

用户代码以 `#include <amb/bus.h>` 引入[头文件](../amb/bus.h)。[根目录的 CMake 配置](../CMakeLists.txt) 递归收集 `amb/` 下的 `.h`、`.hpp` 和 `.cpp`。示例和测试放在各自的目录，避免编入库目标。

## 排版

- C++ 和 CMake 使用 Tab 缩进，宽度为 4。
- **最外层命名空间不增加缩进。** 每嵌套一层命名空间，内部代码增加一个 Tab。匿名命名空间也遵循此规则。最外层的 `namespace amb::detail` 简写按一层处理。
- 命名空间的左花括号与声明同行，右花括号与声明对齐。具名命名空间结束时注明名称。
- 类、函数和控制语句的花括号独占一行，块内正常缩进。`public:`、`protected:` 和 `private:` 与类声明对齐。
- 指针和引用符号靠近类型，例如 `void* object`、`const Message& message`。
- 避免为对齐添加多余空白。

下面的示例中，`IEvent` 与最外层命名空间声明对齐，`type` 中的 `Message` 缩进一级。

```cpp
namespace amb {

class IEvent;

namespace type {

	class Message;

} // namespace type

} // namespace amb
```

## CMake

命令名小写。项目选项和项目级变量使用 `AMB_` 前缀，例如 `AMB_BUILD_TESTS` 和 `AMB_HEADERS`。

## 工具脚本

Python 类型使用大驼峰，函数和变量使用小写下划线，内部名称可加 `_` 前缀。C#、PowerShell 和外部框架接口遵循各自平台的命名约定。
