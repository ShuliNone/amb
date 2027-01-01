#include <amb/bus.h>
#include <array>
#include <cstdint>
#include <list>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace {

using amb::type::Message;
using amb::type::Result;

struct Source
{
	int Value;
	int Calls = 0;

	explicit Source(int value)
		: Value(value)
	{
	}

	int count(const Message&) const { return Calls; }

	int read(const Message&)
	{
		++Calls;
		return Value;
	}
};

bool flag(const Message&) { return true; }

bool testOrder()
{
	auto& bus = amb::Bus::getInstance();
	bus.bindEvent("read", flag);
	amb::Event a(&Source::read, 30);
	amb::Event b(&Source::read, 10);
	amb::Event c(&Source::read, 20);
	auto first = a.share(&Source::count);
	auto second = b.share(&Source::count);
	auto third = c.share(&Source::count);
	const auto bId = bus.bindEvent("read", std::move(b));
	const auto cId = bus.bindEvent("read", std::move(c));
	const auto aId = bus.bindEvent("read", std::move(a));

	static_assert(std::is_void_v<decltype(bus.emit({ "read" }))>);
	static_assert(std::is_same_v<decltype(bus.emit<int>({ "read" })), int>);
	bus.emit<void>({ "read" });
	const auto single = bus.emit<int>({ "read" });
	const auto pair = bus.emit<std::array<int, 2>>({ "read" });
	const auto items = bus.emit<std::vector<int>>({ "read" });
	const auto list = bus.emit<std::list<int>>({ "read" });
	const auto flags = bus.emit<std::vector<bool>>({ "read" });
	const auto empty = bus.emit<std::array<int, 0>>({ "read" });
	bus.unbindEvent(flag);
	bus.unbindEvent("read", aId);
	bus.unbindEvent("read", bId);
	bus.unbindEvent("read", cId);

	if (single != 30 || pair != std::array{ 30, 10 }) return false;
	if (items != std::vector{ 30, 10, 20 } || list != std::list{ 30, 10, 20 }) return false;
	if (flags != std::vector{ true } || !empty.empty()) return false;
	return first({}) == 7 && second({}) == 7 && third({}) == 7;
}

std::vector<int> row(const Message&) { return { 3, 4 }; }

std::map<std::uint64_t, Result> table(const Message&)
{
	std::map<std::uint64_t, Result> values;
	values.try_emplace(9, 52);
	return values;
}

bool testContainers()
{
	auto& bus = amb::Bus::getInstance();
	bus.bindEvent("rows", row);
	bus.bindEvent("rows", table);
	auto rows = bus.emit<std::vector<std::vector<int>>>({ "rows" });
	auto values = bus.emit<std::map<std::uint64_t, Result>>({ "rows" });
	auto numbers = bus.emit<std::vector<int>>({ "rows" });
	bus.unbindEvent(row);
	bus.unbindEvent(table);
	return rows.size() == 1 && rows.front() == std::vector{ 3, 4 } && numbers.empty() && values.at(9).get<int>() == 52;
}

std::unique_ptr<int> owned(const Message&) { return std::make_unique<int>(2); }

Result wrapped(const Message&) { return Result(std::make_unique<int>(5)); }

Result noValue(const Message&) { return {}; }

const std::string& borrowed(const Message& message) { return message.Payload.get<std::string>(); }

bool testOwnership()
{
	auto& bus = amb::Bus::getInstance();
	bus.bindEvent("values", owned);
	bus.bindEvent("values", wrapped);
	bus.bindEvent("values", noValue);
	bus.bindEvent("values", borrowed);
	std::string input = "original";
	auto pointers = bus.emit<std::array<std::unique_ptr<int>, 2>>({ "values", input });
	auto text = bus.emit<std::string>({ "values", input });
	bus.unbindEvent(owned);
	bus.unbindEvent(wrapped);
	bus.unbindEvent(noValue);
	bus.unbindEvent(borrowed);
	return *pointers[0] == 2 && *pointers[1] == 5 && text == "original" && input == text;
}

int fail(const Message&) { throw std::runtime_error("expected"); }

int nested(const Message& message)
{
	auto& bus = amb::Bus::getInstance();
	bus.unbindEvent(message.Identifier, nested);
	return bus.emit<int>({ "inner" }) + 1;
}

bool testMissing()
{
	auto& bus = amb::Bus::getInstance();
	amb::Event source(&Source::read, 41);
	auto count = source.share(&Source::count);
	bus.bindEvent("inner", source);
	bus.bindEvent("outer", fail);
	bus.bindEvent("outer", nested);
	const auto result = bus.emit<int>({ "outer" });
	bus.unbindEvent(fail);
	if (result != 42 || !bus.emit<std::list<int>>({ "outer" }).empty()) return false;

	try
	{
		bus.emit<int>({ "outer" });
		return false;
	}
	catch (const std::out_of_range&)
	{
	}

	try
	{
		bus.emit<std::array<int, 2>>({ "inner" });
		return false;
	}
	catch (const std::length_error&)
	{
		bus.unbindEvent("inner", source);
		return count({}) == 2;
	}
}

} // namespace

int main()
{
	if (!testOrder()) return 1;
	if (!testContainers()) return 2;
	if (!testOwnership()) return 3;
	if (!testMissing()) return 4;
	return 0;
}
