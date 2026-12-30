#pragma once
#include <cstdint>

namespace amb {

struct Message;

class Event
{
public:
	using Handler = void (*)(const Message&);

	Event() noexcept = default;
	Event(Handler handler);

	Event(const Event& other);
	Event(Event&& other) noexcept;

	Event& operator=(const Event& other);
	Event& operator=(Event&& other) noexcept;

	~Event() = default;

	void operator()(const Message& message) const;
	bool operator==(const Event& other) const noexcept;
	explicit operator bool() const noexcept;

	void reset() noexcept;
	std::uint64_t getId() const noexcept;

private:
	friend class Bus;

	std::uint64_t id_ = 0;
	Handler handler_ = nullptr;
};

} // namespace amb
