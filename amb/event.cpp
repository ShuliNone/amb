#include "event.h"
#include <random>
#include <utility>

namespace amb {

namespace {

std::uint64_t nextEventId()
{
	// xorshift64 visits each nonzero ID once per cycle. Zero denotes an empty Event.
	static std::uint64_t sState{ std::random_device{}() + 1ULL };
	sState ^= sState << 13;
	sState ^= sState >> 7;
	sState ^= sState << 17;
	return sState;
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
	if (handler_) handler_(message);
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
