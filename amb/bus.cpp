#include "bus.h"
#include <iterator>
#include <utility>
#include <vector>

namespace amb {

Bus& Bus::getInstance()
{
	static Bus instance;
	return instance;
}

void Bus::bindEvent(const std::string& identifier, Event event)
{
	if (!event) return;

	const auto [first, last] = bindings_.equal_range(identifier);
	for (auto it = first; it != last; ++it)
	{
		if (it->second == event) return;
	}

	bindings_.emplace(identifier, std::move(event));
}

void Bus::unbindEvent(const std::string& identifier, const Event& event)
{
	const auto [first, last] = bindings_.equal_range(identifier);
	for (auto it = first; it != last; ++it)
	{
		if (it->second != event) continue;
		it->second.reset();
		return;
	}
}

void Bus::unbindEvent(const Event& event)
{
	for (auto& binding : bindings_)
	{
		if (binding.second == event) binding.second.reset();
	}
}

void Bus::emit(const Message& message) const
{
	const auto [first, last] = bindings_.equal_range(message.Identifier);
	if (first == last) return;

	// Restore the outer send even when a nested handler throws.
	// Each call reads its own message, so the outer state stays intact.

	// A handler can unregister itself or another receiver during dispatch.
	if (std::next(first) == last)
	{
		first->second(message);
		return;
	}

	std::vector<const Event*> receivers;
	for (auto it = first; it != last; ++it)
	{
		if (it->second) receivers.push_back(&it->second);
	}

	for (const auto* event : receivers)
		(*event)(message);
}

void Bus::reply(const Message& request, const void* payload, Event callback)
{
	if (!request.Callback) return;

	request.Callback({ "reply", payload, std::move(callback) });
}

} // namespace amb
