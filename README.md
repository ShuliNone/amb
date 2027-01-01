# AMB · Application Message Bus

AMB 是一个 C++23 进程内消息总线。发送方给出字符串标识符和可选的数据，所有绑定到该标识符的函数都会在当前线程同步执行。发送方可以忽略返回值，也可以按类型收集结果。

项目还在实验阶段，公开接口可能变化。目前以 Windows x64 和 MSVC 为开发环境。

## 一次发送，两个结果

下面两个函数都接收 `"calculate"`。传入整数 `3` 后，一个返回两倍的值，另一个返回平方。

```cpp
#include <amb/bus.h>
#include <vector>

int twice(const amb::type::Message& message)
{
	return message.Payload.get<int>() * 2;
}

int square(const amb::type::Message& message)
{
	const int value = message.Payload.get<int>();
	return value * value;
}

int main()
{
	auto& bus = amb::Bus::getInstance();
	bus.bindEvent("calculate", twice);
	bus.bindEvent("calculate", square);

	int input = 3;
	auto values = bus.emit<std::vector<int>>({ "calculate", input });

	bus.unbindEvent("calculate", twice);
	bus.unbindEvent("calculate", square);
	return values == std::vector<int>{ 6, 9 } ? 0 : 1;
}
```

结果按 Event ID 升序排列。回调的执行顺序没有保证。只需要触发回调时，直接写 `bus.emit({ "calculate", input });`。

## 在 CMake 项目中使用

将 AMB 放在项目的 `vendor/amb` 目录下。假设上面的程序保存为 `main.cpp`，项目的 `CMakeLists.txt` 可以这样写。

```cmake
cmake_minimum_required(VERSION 3.21)
project(amb_example LANGUAGES CXX)

add_subdirectory(vendor/amb)
add_executable(amb_example main.cpp)
target_link_libraries(amb_example PRIVATE amb::amb)
```

`amb::amb` 会提供头文件路径和 C++23 编译要求。使用支持 C++23 的编译器，并启用 RTTI 和 C++ 异常。

## 使用前要知道的两件事

- **线程**　首次调用 `Bus::getInstance()` 的线程负责总线操作。请在同一线程绑定、解绑、发送和回信。AMB 不会把工作排队转给其他线程。
- **数据寿命**　`Payload` 借用发送方的数据。请让原始对象至少存活到 `emit()` 返回，回调里需要长期保存的数据请自行复制。

[使用指南](doc/usage.md) 介绍成员函数、共享实例、结果来源、回信和解绑。仓库中的 `tests/demo.cpp` 是一个最小的回信示例。

## 构建和测试

仓库自带的预设使用 Visual Studio 2026 x64。在仓库根目录使用支持该生成器的 CMake 运行以下命令。

```powershell
cmake --preset msvc-x64
cmake --build --preset debug
ctest --test-dir build/msvc-x64 -C Debug --output-on-failure
```

## 许可证

GNU General Public License v3.0，全文见仓库根目录的 `LICENSE`。
