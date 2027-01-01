#include "bus.h"
#include <cstdio>
#include <functional>
#include <iterator>
#include <utility>
#include <variant>
#include <vector>

namespace amb {

namespace {

	void removeBinding(auto& bindings, const std::string& identifier, auto matches)
	{
		const auto [first, last] = bindings.equal_range(identifier);
		for (auto it = first; it != last; ++it)
		{
			if (!matches(*it->second)) continue;
			// Destruction of the last owner can reenter the Bus.
			auto event = std::move(it->second);
			bindings.erase(it);
			event->reset();
			return;
		}
	}

} // namespace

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

std::uint64_t Bus::bindingId(const std::string& identifier, const IEvent& event) const
{
	const auto [first, last] = bindings_.equal_range(identifier);
	for (auto it = first; it != last; ++it)
	{
		if (*it->second == event) return it->second->getId();
	}
	return 0;
}

void Bus::unbindEvent(const std::string& identifier, const IEvent& event)
{
	if (!checkOwnerThread(__func__) || !event) return;

	removeBinding(bindings_, identifier, [&event](const IEvent& bound) {
		return bound == event;
	});
}

void Bus::unbindEvent(const std::string& identifier, std::uint64_t id)
{
	if (!checkOwnerThread(__func__) || !id) return;

	removeBinding(bindings_, identifier, [id](const IEvent& bound) {
		return bound.getId() == id;
	});
}

void Bus::unbindEvent(const IEvent& event)
{
	if (!checkOwnerThread(__func__) || !event) return;

	std::erase_if(bindings_, [&event](const auto& binding) {
		if (*binding.second != event) return false;
		binding.second->reset();
		return true;
	});
}

void Bus::dispatch(const type::Message& message, const detail::ResultSink* results) const
{
	if (!checkOwnerThread("emit")) return;

	const auto [first, last] = bindings_.equal_range(message.Identifier);
	if (first == last) return;

	// Restore the outer send even when a nested handler throws.
	// Each call reads its own message, so the outer state stays intact.
	// A handler can unregister itself or another receiver during dispatch.
	if (std::next(first) == last)
	{
		const auto receiver = first->second;
		receiver->dispatch(message, results);
		return;
	}

	std::vector<std::shared_ptr<const IEvent>> receivers;
	for (auto it = first; it != last; ++it)
		receivers.push_back(it->second);

	for (const auto& event : receivers)
		event->dispatch(message, results);
}

void Bus::reply(const type::Message& request, const type::Payload& payload, type::Message::ReplyTarget callback)
{
	if (!getInstance().checkOwnerThread(__func__)) return;

	if (const auto* function = std::get_if<Event<>::Handler>(&request.Callback))
	{
		if (*function) Event(*function).dispatch({ "reply", payload, std::move(callback) });
	}
	else if (const auto* event = std::get_if<std::reference_wrapper<const IEvent>>(&request.Callback))
	{
		event->get().dispatch({ "reply", payload, std::move(callback) });
	}
}

} // namespace amb
