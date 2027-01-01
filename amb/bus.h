#pragma once
#include <concepts>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <thread>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include "event.hpp"
#include "types.hpp"
#include "detail/collect.h"

namespace amb {

class Bus
{
public:
	Bus(const Bus&) = delete;
	Bus& operator=(const Bus&) = delete;

	// Call this on the host thread before any other Bus operation, including reply().
	static Bus& getInstance();

	template <typename THandler, typename... TOwner>
	std::uint64_t bindEvent(const std::string& identifier, Event<THandler, TOwner...> event)
	{
		if (!checkOwnerThread(__func__) || !event) return 0;
		if (const auto id = bindingId(identifier, event)) return id;

		const auto id = event.getId();
		bindings_.emplace(identifier, std::make_shared<decltype(event)>(std::move(event)));
		return id;
	}

	template <typename TFunction>
		requires std::is_function_v<TFunction>
	std::uint64_t bindEvent(const std::string& identifier, TFunction* function)
	{
		return bindEvent(identifier, Event(function));
	}

	void unbindEvent(const std::string& identifier, const IEvent& event);
	void unbindEvent(const std::string& identifier, std::uint64_t id);
	void unbindEvent(const IEvent& event);

	template <typename TFunction>
		requires std::is_function_v<TFunction>
	void unbindEvent(const std::string& identifier, TFunction* function)
	{
		unbindEvent(identifier, Event(function));
	}

	template <typename TFunction>
		requires std::is_function_v<TFunction>
	void unbindEvent(TFunction* function)
	{
		unbindEvent(Event(function));
	}

	// Typed results use exact matches in ascending Event ID order.
	// A missing scalar throws out_of_range. An incomplete array throws length_error.
	template <typename T = void>
		requires(std::same_as<T, void> || (std::same_as<T, std::remove_cvref_t<T>> && std::is_move_constructible_v<T>))
	auto emit(const type::Message& message) const
	{
		if constexpr (std::same_as<T, void>)
		{
			dispatch(message, nullptr);
		}
		else if constexpr (std::same_as<T, type::Result>)
		{
			std::map<std::uint64_t, type::Result> results;
			const detail::ResultSink sink(results);
			dispatch(message, &sink);
			return results;
		}
		else
		{
			return detail::collect(std::type_identity<T>{}, [&](const detail::ResultSink* sink) {
				dispatch(message, sink);
			});
		}
	}

	// Deliver only to this request's callback. The optional callback accepts a further reply.
	static void reply(const type::Message& request, const type::Payload& payload = {}, type::Message::ReplyTarget callback = {});

private:
	Bus() = default;
	~Bus() = default;

	bool checkOwnerThread(const char* operation) const noexcept;
	std::uint64_t bindingId(const std::string& identifier, const IEvent& event) const;
	void dispatch(const type::Message& message, const detail::ResultSink* results) const;

	const std::thread::id ownerThread_ = std::this_thread::get_id();
	std::unordered_multimap<std::string, std::shared_ptr<IEvent>> bindings_;
};

} // namespace amb
