#include <amb/types.hpp>
#include <amb/bus.h>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>

namespace {

static_assert(std::is_constructible_v<amb::type::Message, std::string, const amb::type::Payload&>);
static_assert(!std::is_copy_constructible_v<amb::type::Message> && !std::is_move_constructible_v<amb::type::Message>);
static_assert(std::is_nothrow_copy_constructible_v<amb::type::Payload> && std::is_nothrow_move_constructible_v<amb::type::Payload>);
static_assert(std::is_nothrow_copy_assignable_v<amb::type::Payload> && std::is_nothrow_move_assignable_v<amb::type::Payload>);
static_assert(!std::is_constructible_v<amb::type::Payload, std::string&&> && !std::is_constructible_v<amb::type::Payload, const std::string&&>);
static_assert(!std::is_copy_constructible_v<amb::type::Result> && !std::is_copy_assignable_v<amb::type::Result>);
static_assert(std::is_nothrow_move_constructible_v<amb::type::Result> && std::is_nothrow_move_assignable_v<amb::type::Result>);
static_assert(!std::is_default_constructible_v<amb::detail::IContent>);
static_assert(!std::is_convertible_v<const amb::type::Payload&, const amb::detail::IContent&>);
static_assert(!std::is_convertible_v<const amb::type::Result&, const amb::detail::IContent&>);

bool testPayload()
{
	int value = 12;
	const amb::type::Message direct{ "test", value };
	const amb::type::Message pointer{ "test", &value };
	const amb::type::Message forwarded{ "next", direct.Payload };
	const amb::type::Message empty{ "test" };
	const auto& data = direct.Payload;
	if (empty.Payload.hasValue() || empty.Payload.getType() != typeid(void)) return false;
	if (!data.is<int>() || &data.get<int>() != &value) return false;
	if (&forwarded.Payload.get<int>() != &value) return false;
	auto copy = data;
	auto moved = std::move(copy);
	amb::type::Payload assigned;
	assigned = data;
	copy = std::move(assigned);
	++value;
	if (&moved.get<int>() != &value || &copy.get<int>() != &value) return false;
	if (pointer.Payload.get<int>() != 13) return false;

	try
	{
		data.get<float>();
	}
	catch (const std::bad_cast&)
	{
		return true;
	}
	return false;
}

bool testResult()
{
	amb::type::Result result(std::make_unique<int>(42));
	const auto view = result.asPayload();
	amb::type::Result moved(std::move(result));
	if (result.hasValue() || result.getType() != typeid(void)) return false;

	amb::type::Result target(std::make_shared<int>(7));
	const std::weak_ptr<int> previous = target.get<std::shared_ptr<int>>();
	target = std::move(moved);
	if (!previous.expired() || moved.hasValue()) return false;
	if (&view.get<std::unique_ptr<int>>() != &target.get<std::unique_ptr<int>>()) return false;
	auto value = target.take<std::unique_ptr<int>>();
	return !target.hasValue() && value && *value == 42;
}

int gReceived = 0;

void receive(const amb::type::Message& message)
{
	gReceived = message.Payload.get<int>();
}

void forwardPayload(const amb::type::Message& message)
{
	amb::Bus::getInstance().emit({ "next", message.Payload });
}

bool testForwardPayload()
{
	auto& bus = amb::Bus::getInstance();
	int input = 37;
	bus.bindEvent("forward", forwardPayload);
	bus.bindEvent("next", receive);
	bus.emit({ "forward", input });
	bus.unbindEvent("forward", forwardPayload);
	bus.unbindEvent("next", receive);
	return gReceived == input;
}

bool testReplyPayload()
{
	int input = 17;
	const amb::type::Message request{ "echo", input, receive };
	amb::Bus::reply(request, request.Payload);
	if (gReceived != input) return false;

	const amb::type::Result result(23);
	amb::Bus::reply(request, result.asPayload());
	return gReceived == result.get<int>();
}

int calculate(const amb::type::Message& message)
{
	amb::Bus::getInstance().unbindEvent(message.Identifier, calculate);
	return 2 * message.Payload.get<int>();
}

amb::type::Result makeResult(const amb::type::Message& message)
{
	if (!message.Payload.hasValue()) return {};
	return amb::type::Result(std::make_unique<int>(message.Payload.get<int>()));
}

bool testDirectResult()
{
	auto& bus = amb::Bus::getInstance();
	const auto id = bus.bindEvent("direct", makeResult);
	int input = 42;
	auto results = bus.emit<amb::type::Result>({ "direct", input });
	const bool empty = bus.emit<amb::type::Result>({ "direct" }).empty();
	bus.unbindEvent("direct", makeResult);
	return empty && results.size() == 1 && *results.at(id).take<std::unique_ptr<int>>() == input;
}

void reply(const amb::type::Message& message)
{
	const int value = message.Payload.get<int>() + 1;
	amb::Bus::reply(message, value);
}

struct Panel
{
	std::string Text = "answer";

	const std::string& label(const amb::type::Message&) const { return Text; }
};

bool testDispatch()
{
	auto& bus = amb::Bus::getInstance();
	amb::Event label(&Panel::label);
	amb::Event otherLabel(&Panel::label);
	const auto numberId = bus.bindEvent("calculate", calculate);
	const auto labelId = bus.bindEvent("calculate", label);
	const auto otherId = bus.bindEvent("calculate", otherLabel);
	if (!numberId || !labelId || labelId == label.getId()) return false;
	if (!otherId || labelId == otherId) return false;
	if (bus.bindEvent("calculate", calculate) != numberId) return false;
	bus.bindEvent("calculate", reply);

	int input = 21;
	auto results = bus.emit<amb::type::Result>({ "calculate", input, receive });
	static_assert(std::is_same_v<decltype(results), std::map<std::uint64_t, amb::type::Result>>);
	bus.unbindEvent(label);
	bus.unbindEvent(otherLabel);
	bus.unbindEvent(reply);
	label.reset();
	otherLabel.reset();
	if (results.size() != 3 || gReceived != 22) return false;
	if (results.at(labelId).get<std::string>() != "answer") return false;
	if (results.at(otherId).get<std::string>() != "answer") return false;

	bus.bindEvent("display", receive);
	bus.emit({ "display", results.at(numberId).asPayload() });
	bus.unbindEvent(receive);
	return gReceived == 42 && bus.emit<amb::type::Result>({ "calculate", input }).empty();
}

} // namespace

int main()
{
	if (!testPayload()) return 1;
	if (!testResult()) return 2;
	if (!testDispatch()) return 3;
	if (!testDirectResult()) return 4;
	if (!testReplyPayload()) return 5;
	if (!testForwardPayload()) return 6;
	return 0;
}
