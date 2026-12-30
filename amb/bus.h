#pragma once
#include <string>
#include <unordered_map>
#include "event.h"

namespace amb {

struct Message
{
	std::string Identifier;
	// The payload is borrowed. Use it and reply only during synchronous delivery.
	const void* Payload = nullptr;
	Event Callback{};

	// Declaring move assignment also disables copying and move construction, keeping Message an aggregate.
	Message& operator=(Message&&) = delete;
};

class Bus
{
public:
	Bus(const Bus&) = delete;
	Bus& operator=(const Bus&) = delete;

	static Bus& getInstance();

	void bindEvent(const std::string& identifier, Event event);
	void unbindEvent(const std::string& identifier, const Event& event);
	void unbindEvent(const Event& event);

	void emit(const Message& message) const;

	// Deliver only to this request's callback. The optional callback accepts a further reply.
	static void reply(const Message& request, const void* payload = nullptr, Event callback = {});

private:
	Bus() = default;
	~Bus() = default;

	std::unordered_multimap<std::string, Event> bindings_;
};

} // namespace amb
