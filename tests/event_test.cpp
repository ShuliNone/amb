#include <amb/event.hpp>
#include <amb/bus.h>
#include <cstdint>
#include <memory>
#include <type_traits>
#include <utility>

namespace {

int gRefreshes = 0;

void onRefresh(const amb::type::Message&)
{
	++gRefreshes;
}

int calculate(const amb::type::Message& message)
{
	return 2 * message.Payload.get<int>();
}

struct Panel
{
	int Count = 0;

	int refresh(const amb::type::Message& request)
	{
		++Count;
		amb::Bus::reply(request, &Count);
		return Count;
	}

	void receive(const amb::type::Message& response)
	{
		Count += response.Payload.get<int>();
	}

	int& count(const amb::type::Message&) { return Count; }
};

bool testDirectCall()
{
	const int input = 6;
	amb::Event twice(calculate);
	static_assert(std::is_same_v<decltype(twice({ "calculate", &input })), int>);
	if (twice({ "calculate", &input }) != 12) return false;

	amb::Event count(&Panel::count);
	static_assert(!std::is_constructible_v<decltype(count), Panel&, decltype(&Panel::count)>);
	static_assert(std::is_same_v<decltype(count({ "count" })), int&>);
	count({ "count" }) = 7;
	return count({ "count" }) == 7;
}

bool testIdentity()
{
	amb::Event original(&Panel::refresh);
	amb::Event copy(original);
	if (copy != original || copy.getId() == original.getId()) return false;
	auto read = copy.share(&Panel::count);
	if (!read || read.getId() == copy.getId()) return false;
	if (original({ "refresh" }) != 1 || read({ "count" }) != 1) return false;

	const auto id = copy.getId();
	amb::Event moved(std::move(copy));
	if (copy || copy.getId() != 0 || moved.getId() != id || copy.share(&Panel::count)) return false;
	moved.reset();
	return !moved && !moved.share(&Panel::count) && original && read({ "count" }) == 1;
}

bool testBroadcast()
{
	auto& bus = amb::Bus::getInstance();
	amb::Event left(&Panel::refresh);
	amb::Event right(&Panel::refresh);
	amb::Event receive(&Panel::receive);
	auto leftCount = left.share(&Panel::count);
	auto rightCount = right.share(&Panel::count);
	auto senderCount = receive.share(&Panel::count);
	static_assert(!std::is_convertible_v<decltype(receive)&&, amb::type::Message::ReplyTarget>);

	bus.bindEvent("refresh", onRefresh);
	const auto leftId = bus.bindEvent("refresh", left);
	const auto rightId = bus.bindEvent("refresh", right);
	if (!leftId || !rightId || leftId == rightId) return false;
	if (bus.bindEvent("refresh", left.share(&Panel::refresh)) != leftId) return false;
	bus.unbindEvent("other", leftId);
	bus.unbindEvent("refresh", left.getId());
	bus.emit({ "refresh", nullptr, receive });
	const bool once = gRefreshes == 1 && leftCount({}) == 1 && rightCount({}) == 1 && senderCount({}) == 2;

	bus.unbindEvent("refresh", leftId);
	bus.unbindEvent("refresh", leftId);
	receive.reset();
	bus.emit({ "refresh", nullptr, receive });
	bus.unbindEvent(right);
	bus.unbindEvent(onRefresh);
	bus.emit({ "refresh" });
	return once && gRefreshes == 2 && leftCount({}) == 1 && rightCount({}) == 2 && senderCount({}) == 2;
}

struct Counter final
{
	inline static int Live = 0;
	std::unique_ptr<int> Value;

	explicit Counter(std::unique_ptr<int> value)
		: Value(std::move(value))
	{
		++Live;
	}

	Counter(const Counter&) = delete;
	Counter(Counter&&) = delete;
	~Counter() { --Live; }

	void add(const amb::type::Message&) { ++*Value; }

	const int& finish(const amb::type::Message& message) const noexcept
	{
		amb::Bus::getInstance().unbindEvent(message.Identifier, message.Payload.get<std::uint64_t>());
		return *Value;
	}
};

bool testLifetime()
{
	auto& bus = amb::Bus::getInstance();
	auto input = std::make_unique<int>(10);
	amb::Event add(&Counter::add, std::move(input));
	auto finish = add.share(&Counter::finish);
	if (input || Counter::Live != 1) return false;
	const auto addId = bus.bindEvent("add", std::move(add));
	const auto finishId = bus.bindEvent("finish", std::move(finish));
	if (!addId || !finishId || add || finish) return false;
	bus.emit({ "add" });
	bus.unbindEvent("add", addId);
	if (Counter::Live != 1) return false;
	const auto value = bus.emit<int>({ "finish", finishId });
	return value == 11 && Counter::Live == 0 && bus.emit<amb::type::Result>({ "finish", finishId }).empty();
}

struct Pair
{
	std::uint64_t First = 0;
	std::uint64_t Second = 0;
};

struct Stopper
{
	int stop(const amb::type::Message& message)
	{
		const auto& ids = message.Payload.get<Pair>();
		auto& bus = amb::Bus::getInstance();
		bus.unbindEvent(message.Identifier, ids.First);
		bus.unbindEvent(message.Identifier, ids.Second);
		return 1;
	}
};

bool testSnapshot()
{
	auto& bus = amb::Bus::getInstance();
	Pair ids;
	ids.First = bus.bindEvent("stop", amb::Event(&Stopper::stop));
	ids.Second = bus.bindEvent("stop", amb::Event(&Stopper::stop));
	const auto results = bus.emit<amb::type::Result>({ "stop", ids });
	return ids.First != ids.Second && results.size() == 1 && results.begin()->second.get<int>() == 1 && bus.emit<amb::type::Result>({ "stop", ids }).empty();
}

} // namespace

int main()
{
	if (!testDirectCall()) return 1;
	if (!testIdentity()) return 2;
	if (!testBroadcast()) return 3;
	if (!testLifetime()) return 4;
	if (!testSnapshot()) return 5;
	return 0;
}
