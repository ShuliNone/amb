#pragma once
#include <memory>
#include <string>
#include <thread>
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

	// Call this on the host thread before any other Bus operation, including reply().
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

	bool checkOwnerThread(const char* operation) const noexcept;

	const std::thread::id ownerThread_ = std::this_thread::get_id();
	std::unordered_multimap<std::string, std::shared_ptr<Event>> bindings_;
};

} // namespace amb
