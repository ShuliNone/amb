#include "event.h"
#include <atomic>
#include <cstdio>
#include <exception>
#include <utility>
#include "bus.h"

namespace amb {

namespace {

std::uint64_t nextEventId()
{
	// xorshift64 visits each nonzero ID once per cycle. Zero denotes an empty Event.
	// The counter now visits the same range in ascending order.
	static std::atomic<std::uint64_t> sNextId{ 1 };
	std::uint64_t id;
	do
	{
		id = sNextId.fetch_add(1, std::memory_order_relaxed);
	}
	while (id == 0);
	return id;
}

} // namespace

Event::Event(Handler handler)
	: id_(handler ? nextEventId() : 0), handler_(handler)
{
}

Event::Event(const Event& other)
	: Event(other.handler_)
{
}

Event::Event(Event&& other) noexcept
	: id_(std::exchange(other.id_, 0)), handler_(std::exchange(other.handler_, nullptr))
{
}

Event& Event::operator=(const Event& other)
{
	if (this != &other) *this = Event(other);
	return *this;
}

Event& Event::operator=(Event&& other) noexcept
{
	if (this == &other) return *this;

	id_ = std::exchange(other.id_, 0);
	handler_ = std::exchange(other.handler_, nullptr);
	return *this;
}

void Event::operator()(const Message& message) const
{
	if (!handler_) return;

	// A handler can unbind itself before throwing.
	const auto eventId = static_cast<unsigned long long>(id_);
	try
	{
		handler_(message);
	}
	catch (const std::exception& error)
	{
		std::fprintf(stderr, "AMB: Event %llu failed for '%s': %s\n", eventId, message.Identifier.c_str(), error.what());
	}
	catch (...)
	{
		std::fprintf(stderr, "AMB: Event %llu failed for '%s': unknown C++ exception\n", eventId, message.Identifier.c_str());
	}
}

bool Event::operator==(const Event& other) const noexcept
{
	return handler_ == other.handler_;
}

Event::operator bool() const noexcept
{
	return handler_ != nullptr;
}

void Event::reset() noexcept
{
	id_ = 0;
	handler_ = nullptr;
}

std::uint64_t Event::getId() const noexcept
{
	return id_;
}

} // namespace amb
