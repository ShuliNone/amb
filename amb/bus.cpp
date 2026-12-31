#include "bus.h"
#include <cstdio>
#include <iterator>
#include <utility>
#include <vector>

namespace amb {

Bus& Bus::getInstance()
{
	static Bus instance;
	return instance;
}

bool Bus::checkOwnerThread(const char* operation) const noexcept
{
	if (std::this_thread::get_id() == ownerThread_) return true;

	std::fprintf(stderr, "AMB: Bus::%s must run on the owner thread.\n", operation);
	return false;
}

void Bus::bindEvent(const std::string& identifier, Event event)
{
	if (!checkOwnerThread(__func__)) return;
	if (!event) return;

	const auto [first, last] = bindings_.equal_range(identifier);
	for (auto it = first; it != last; ++it)
	{
		if (*it->second == event) return;
	}

	bindings_.emplace(identifier, std::make_shared<Event>(std::move(event)));
}

void Bus::unbindEvent(const std::string& identifier, const Event& event)
{
	if (!checkOwnerThread(__func__)) return;

	const auto [first, last] = bindings_.equal_range(identifier);
	for (auto it = first; it != last; ++it)
	{
		if (*it->second != event) continue;
		it->second->reset();
		bindings_.erase(it);
		return;
	}
}

void Bus::unbindEvent(const Event& event)
{
	if (!checkOwnerThread(__func__)) return;

	std::erase_if(bindings_, [&event](const auto& binding) {
		if (*binding.second != event) return false;
		binding.second->reset();
		return true;
	});
}

void Bus::emit(const Message& message) const
{
	if (!checkOwnerThread(__func__)) return;

	const auto [first, last] = bindings_.equal_range(message.Identifier);
	if (first == last) return;

	// Restore the outer send even when a nested handler throws.
	// Each call reads its own message, so the outer state stays intact.

	// A handler can unregister itself or another receiver during dispatch.
	if (std::next(first) == last)
	{
		const auto receiver = first->second;
		(*receiver)(message);
		return;
	}

	std::vector<std::shared_ptr<const Event>> receivers;
	for (auto it = first; it != last; ++it)
		receivers.push_back(it->second);

	for (const auto& event : receivers)
		(*event)(message);
}

void Bus::reply(const Message& request, const void* payload, Event callback)
{
	if (!getInstance().checkOwnerThread(__func__)) return;
	if (!request.Callback) return;

	request.Callback({ "reply", payload, std::move(callback) });
}

} // namespace amb
