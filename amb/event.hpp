#pragma once
#include <concepts>
#include <cstdint>
#include <functional>
#include <memory>
#include <tuple>
#include <type_traits>
#include <utility>
#include "types.hpp"
#include "detail/result_sink.h"

namespace amb {

template <typename THandler = void (*)(const type::Message&), typename... TOwner>
class Event;

// interface
class IEvent
{
public:
	virtual ~IEvent() = default;

	// Broadcast and reply share this guarded entry point. Both ignore return values.
	void dispatch(const type::Message& message) const noexcept { dispatch(message, nullptr); }
	bool operator==(const IEvent& other) const noexcept;
	explicit operator bool() const noexcept { return id_ != 0; }

	void reset() noexcept;
	std::uint64_t getId() const noexcept { return id_; }

private:
	friend class Bus;

	template <typename, typename...>
	friend class Event;

	IEvent() noexcept = default;
	explicit IEvent(bool valid) noexcept;
	IEvent(const IEvent& other) noexcept;
	IEvent(IEvent&& other) noexcept;

	IEvent& operator=(const IEvent& other) noexcept;
	IEvent& operator=(IEvent&& other) noexcept;

	void dispatch(const type::Message& message, const detail::ResultSink* results) const noexcept;
	virtual void invoke(const type::Message& message, const detail::ResultSink* results) const = 0;
	virtual bool sameTarget(const IEvent& other) const noexcept = 0;
	virtual void clearTarget() noexcept = 0;

	std::uint64_t id_ = 0;
};

template <typename THandler, typename... TOwner>
class Event final : public IEvent
{
	using Target = std::tuple<THandler, std::shared_ptr<TOwner>...>;

	static_assert((sizeof...(TOwner) == 0 && std::is_pointer_v<THandler> && std::is_function_v<std::remove_pointer_t<THandler>>) ||
					  (sizeof...(TOwner) == 1 && std::is_member_function_pointer_v<THandler>),
				  "Event requires a function pointer or an object and a member function pointer");
	static_assert(std::is_invocable_v<THandler, TOwner*..., const type::Message&>, "Event handlers must accept const amb::type::Message&");

public:
	using Handler = THandler;

	Event() noexcept = default;

	Event(std::type_identity_t<THandler> handler) noexcept
		requires(sizeof...(TOwner) == 0)
		: IEvent(handler != nullptr), target_(handler)
	{
	}

	// Previous contract for external instances
	// A member target is borrowed. Unbind it before its owner is destroyed.
	// Member events now create the instance. Copies and share() keep it alive together.
	template <typename... TArgs>
		requires(sizeof...(TOwner) == 1 && (std::constructible_from<TOwner, TArgs...> && ...))
	explicit Event(std::type_identity_t<THandler> handler, TArgs&&... args)
		: IEvent(handler != nullptr), target_(handler, (handler ? std::make_shared<TOwner>(std::forward<TArgs>(args)...) : nullptr)...)
	{
	}

	Event(const Event&) = default;
	Event(Event&& other) noexcept
		: IEvent(std::move(other)), target_(std::exchange(other.target_, {}))
	{
	}

	Event& operator=(const Event&) = default;
	Event& operator=(Event&& other) noexcept
	{
		if (this != &other)
		{
			IEvent::operator=(std::move(other));
			target_ = std::exchange(other.target_, {});
		}
		return *this;
	}

	template <typename TMethod>
		requires(sizeof...(TOwner) == 1 && std::is_member_function_pointer_v<TMethod> && std::is_invocable_v<TMethod, TOwner*..., const type::Message&>)
	[[nodiscard]] auto share(TMethod method) const noexcept
	{
		using SharedEvent = Event<TMethod, TOwner...>;
		if (!*this || !method) return SharedEvent{};
		return SharedEvent(typename SharedEvent::Target{ method, std::get<1>(target_) });
	}

	// A direct non-void call preserves the handler's return type and exceptions.
	decltype(auto) operator()(const type::Message& message) const
	{
		if constexpr (std::is_void_v<std::invoke_result_t<THandler, TOwner*..., const type::Message&>>)
		{
			dispatch(message);
		}
		else
		{
			if (!*this) throw std::bad_function_call{};
			const auto target = target_;
			return call(target, message);
		}
	}

private:
	template <typename, typename...>
	friend class Event;

	explicit Event(Target target) noexcept
		: IEvent(true), target_(std::move(target))
	{
	}

	static decltype(auto) call(const Target& target, const type::Message& message)
	{
		return std::invoke(std::get<0>(target), std::get<std::shared_ptr<TOwner>>(target)..., message);
	}

	void invoke(const type::Message& message, const detail::ResultSink* results) const override
	{
		// Keep the instance alive through capture of any returned member reference.
		const auto target = target_;
		using ReturnType = decltype(call(target, message));
		if (!results) return static_cast<void>(call(target, message));

		// The handler may unbind itself and clear its ID before returning.
		const auto id = getId();
		if constexpr (std::is_reference_v<ReturnType>)
		{
			// A reference belongs to the handler. Never move from the referenced object.
			const auto& value = call(target, message);
			if constexpr (std::constructible_from<type::Result, decltype(value)>)
			{
				results->put(id, value);
			}
		}
		else if constexpr (std::is_same_v<std::remove_cv_t<ReturnType>, type::Result>)
		{
			auto result = call(target, message);
			if (result.hasValue()) results->put(id, std::move(result));
		}
		else if constexpr (std::constructible_from<type::Result, ReturnType>)
		{
			results->put(id, call(target, message));
		}
		else
		{
			static_cast<void>(call(target, message));
		}
	}

	bool sameTarget(const IEvent& other) const noexcept override
	{
		const auto* event = dynamic_cast<const Event*>(&other);
		return event && target_ == event->target_;
	}

	void clearTarget() noexcept override { target_ = {}; }

	Target target_{};
};

template <typename TFunction>
	requires std::is_function_v<TFunction>
Event(TFunction*) -> Event<TFunction*>;

template <typename TMethod, typename TOwner, typename... TArgs>
	requires std::is_function_v<TMethod>
Event(TMethod TOwner::*, TArgs&&...) -> Event<TMethod TOwner::*, TOwner>;

} // namespace amb
