#include "event.hpp"
#include <atomic>
#include <cstdio>
#include <exception>
#include <utility>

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

IEvent::IEvent(bool valid) noexcept
	: id_(valid ? nextEventId() : 0)
{
}

IEvent::IEvent(const IEvent& other) noexcept
	: IEvent(other.id_ != 0)
{
}

IEvent::IEvent(IEvent&& other) noexcept
	: id_(std::exchange(other.id_, 0))
{
}

IEvent& IEvent::operator=(const IEvent& other) noexcept
{
	if (this != &other) id_ = other.id_ ? nextEventId() : 0;
	return *this;
}

IEvent& IEvent::operator=(IEvent&& other) noexcept
{
	if (this != &other) id_ = std::exchange(other.id_, 0);
	return *this;
}

void IEvent::dispatch(const type::Message& message, const detail::ResultSink* results) const noexcept
{
	if (!*this) return;

	// A handler can unbind itself before throwing.
	const auto eventId = static_cast<unsigned long long>(id_);
	try
	{
		invoke(message, results);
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

bool IEvent::operator==(const IEvent& other) const noexcept
{
	if (!*this || !other) return !*this && !other;
	return sameTarget(other);
}

void IEvent::reset() noexcept
{
	id_ = 0;
	clearTarget();
}

} // namespace amb
