# AMB 使用指南

[首页](../README.md) 有 CMake 接入方法和一个完整的广播示例。下面的三个程序可以分别保存为 `main.cpp` 运行。

## 选择通信方式

| 需求 | 写法 |
| --- | --- |
| 通知所有接收方 | `bus.emit({ "refresh" })` |
| 给接收方传入数据 | `bus.emit({ "refresh", input })` |
| 接收一个整数结果 | `bus.emit<int>({ "count" })` |
| 接收所有整数结果 | `bus.emit<std::vector<int>>({ "count" })` |
| 确认每个结果来自哪个 Event | `bus.emit<amb::type::Result>({ "count" })` |
| 让接收方主动回信 | `bus.emit({ "ping", nullptr, onPong })` |

每次调用都会重新发送消息。若要同时知道结果和来源，发送一次并保留返回的结果表即可。

## 两个成员函数共用一个实例

下面的计数器从 10 开始。第一次发送把计数加到 13，第二次发送读取同一个计数器。

```cpp
#include <amb/bus.h>

class Counter
{
public:
	explicit Counter(int initial) : value_(initial) {}

	void add(const amb::type::Message& message)
	{
		value_ += message.Payload.get<int>();
	}

	int read(const amb::type::Message&) const
	{
		return value_;
	}

private:
	int value_;
};

int main()
{
	auto& bus = amb::Bus::getInstance();
	amb::Event add(&Counter::add, 10);
	auto read = add.share(&Counter::read);

	const auto addId = bus.bindEvent("counter.add", add);
	const auto readId = bus.bindEvent("counter.read", read);

	int amount = 3;
	bus.emit({ "counter.add", amount });
	const int value = bus.emit<int>({ "counter.read" });

	bus.unbindEvent("counter.add", addId);
	bus.unbindEvent("counter.read", readId);
	return value == 13 ? 0 : 1;
}
```

`Event` 把成员函数指针后面的参数交给所属类的构造函数。这里的 `10` 传给了 `Counter(int)`。单独构造两个成员 Event 会创建两个实例，用 `share()` 可以让它们操作同一个实例。最后一个持有者释放后，实例随之销毁。

### 注册和解绑

- `bindEvent()` 返回这次绑定实际使用的 ID。传入具名 Event 时，按值复制会生成新 ID。移动则转移原 ID，源 Event 变为空。
- 在同一标识符下重复绑定同一普通函数，或同一实例的同一成员函数，会得到已有的绑定 ID。不同实例可以响应同一个标识符。
- 用 `bus.unbindEvent(name, id)` 移除指定绑定。普通函数也可以直接用 `bus.unbindEvent(name, function)`。省略标识符的 `bus.unbindEvent(function)` 会移除该函数在所有标识符下的绑定。

## 按来源读取不同类型的返回值

假设两个处理函数响应同一个查询，一个返回数量，另一个返回名称。用绑定时取得的 ID 可以直接找到各自的值。

```cpp
#include <amb/bus.h>
#include <string>

int count(const amb::type::Message&)
{
	return 3;
}

std::string name(const amb::type::Message&)
{
	return "mesh";
}

int main()
{
	auto& bus = amb::Bus::getInstance();
	const auto countId = bus.bindEvent("inspect", count);
	const auto nameId = bus.bindEvent("inspect", name);

	auto results = bus.emit<amb::type::Result>({ "inspect" });
	const int total = results.at(countId).get<int>();
	const auto& label = results.at(nameId).get<std::string>();

	bus.unbindEvent("inspect", countId);
	bus.unbindEvent("inspect", nameId);
	return total == 3 && label == "mesh" ? 0 : 1;
}
```

这里的 `results` 是 `std::map<std::uint64_t, amb::type::Result>`。示例已知两个函数都能返回值。若某一项可能缺失，先用 `results.find(id)` 检查，再读取对应的值。

### 如何选择返回类型

`emit<T>()` 仍然调用所有匹配标识符的有效接收方。模板参数决定收集哪些结果。类型必须精确匹配，例如返回的 `int` 不会被收集为 `double`。

| 模板参数 | 收集规则 | 没有匹配值或数量不足时 |
| --- | --- | --- |
| 省略或 `void` | 忽略返回值 | 正常结束 |
| 单个值类型 `T` | 取匹配结果中 Event ID 最小的一项 | 抛出 `std::out_of_range` |
| `std::vector<T>` 或 `std::list<T>` | 按 Event ID 升序收集所有匹配项 | 返回空容器 |
| `std::array<T, N>` | 按 Event ID 升序取前 N 项 | 少于 N 项时抛出 `std::length_error` |
| `amb::type::Result` | 按 ID 保存各自的结果，可混合类型 | 返回空表 |

如果处理函数本身返回 `std::vector<int>`，用 `emit<std::vector<std::vector<int>>>()` 可以保留每个处理函数返回的完整向量。

## 接收方主动回信

当接收方需要决定何时回信、回几次时，可以在消息的第三个参数中传入回调。下面的 `onPing` 在返回之前调用了 `onPong`。

```cpp
#include <amb/bus.h>

int gAnswer = 0;

void onPong(const amb::type::Message& response)
{
	gAnswer = response.Payload.get<int>();
}

void onPing(const amb::type::Message& request)
{
	int answer = 42;
	amb::Bus::reply(request, answer);
}

int main()
{
	auto& bus = amb::Bus::getInstance();
	bus.bindEvent("ping", onPing);
	bus.emit({ "ping", nullptr, onPong });
	bus.unbindEvent("ping", onPing);
	return gAnswer == 42 ? 0 : 1;
}
```

`reply()` 直接调用原消息指定的回调。回信的标识符为 `"reply"`，无需向 Bus 注册这个名字。没有指定回调时，`reply()` 直接结束。回调可使用示例中的普通函数，也可使用存活到本次发送结束的具名 Event。回信与函数的 `return` 相互独立。

## 数据可以保留多久

| 类型 | 持有的内容 | 使用约定 |
| --- | --- | --- |
| `amb::type::Message` | 标识符、Payload 和可选回调 | 不可复制或移动。处理函数通过 `const amb::type::Message&` 接收 |
| `amb::type::Payload` | 借用的数据地址和类型信息 | 复制视图不会延长原始对象的寿命。传入 `value` 和 `&value` 都可以借用同一个对象 |
| `amb::type::Result` | 自己保存的返回值 | 只可移动。若值本身是指针或视图，仍需保证它指向的数据有效 |

读取前可以用 `hasValue()` 和 `is<T>()` 检查内容。`get<T>()` 返回只读引用，内容为空或类型不匹配时抛出 `std::bad_cast`。

要把某个结果继续发给其他接收方，可以写 `bus.emit({ "next", result.asPayload() });`。在发送结束前保留原结果。需要取走结果时，`result.take<T>()` 支持移动构造不抛异常的值类型，成功后结果变为空。

## 广播过程中发生变化

- 每次发送以开始时的接收方为准。新增绑定可以参与之后的发送，包括回调里发起的嵌套发送。
- 解绑立即生效。尚未执行的接收方若已被解绑，本轮也会跳过它。请勿依赖多个回调之间的执行顺序。
- Bus 捕获处理函数抛出的 C++ 异常并写入标准错误流，然后继续分发。失败的回调不提供结果。收集单值或定长数组时，调用方仍需处理结果不足的异常。
