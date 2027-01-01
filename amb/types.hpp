#pragma once
#include <concepts>
#include <cstddef>
#include <functional>
#include <string>
#include <type_traits>
#include <typeinfo>
#include <variant>

namespace amb {

class IEvent;

namespace type {

	class Payload;
	class Result;

} // namespace type

namespace detail {

	// interface
	class IContent
	{
	protected:
		bool hasValue() const noexcept;
		const std::type_info& getType() const noexcept;

		template <typename T>
		bool is() const noexcept;

		template <typename T>
		const T& get() const&;

		template <typename T>
		const T& get() const&& = delete;

		~IContent() = default;

	private:
		friend class type::Payload;
		friend class type::Result;

		IContent() noexcept = default;
		IContent(const void* data, const std::type_info& type) noexcept;
		IContent(const IContent&) = default;
		IContent& operator=(const IContent&) = default;

		const void* data_ = nullptr;
		const std::type_info* type_ = nullptr;
	};

} // namespace detail

namespace type {

	class Payload final : private detail::IContent
	{
	public:
		using IContent::get;
		using IContent::getType;
		using IContent::hasValue;
		using IContent::is;

		Payload() noexcept = default;
		Payload(std::nullptr_t) noexcept;

		template <typename T, typename TValue = std::remove_reference_t<T>>
			requires(std::is_lvalue_reference_v<T> && std::is_object_v<TValue> && !std::is_pointer_v<TValue> && !std::is_volatile_v<TValue> && !std::is_base_of_v<detail::IContent, TValue>)
		Payload(T&& value) noexcept;

		// Passing &value borrows the pointed-to object, just like passing value.
		template <typename T>
			requires(std::is_object_v<T> && !std::is_volatile_v<T> && !std::is_base_of_v<detail::IContent, T>)
		Payload(T* value) noexcept;

	private:
		friend class Result;
		explicit Payload(const IContent& content) noexcept;
	};

	class Result final : private detail::IContent
	{
	public:
		using IContent::get;
		using IContent::getType;
		using IContent::hasValue;
		using IContent::is;

		Result() noexcept = default;

		template <typename T>
			requires(!std::is_base_of_v<detail::IContent, std::remove_cvref_t<T>> && !std::is_array_v<std::remove_cvref_t<T>> && std::constructible_from<std::remove_cvref_t<T>, T &&>)
		explicit Result(T&& value);

		Result(const Result&) = delete;
		Result& operator=(const Result&) = delete;

		Result(Result&& other) noexcept;
		Result& operator=(Result&& other) noexcept;
		~Result();

		// A forwarded view is valid only while the stored value remains alive.
		Payload asPayload() const& noexcept;
		Payload asPayload() const&& = delete;

		template <typename T>
			requires(std::same_as<T, std::remove_cvref_t<T>> && std::is_nothrow_move_constructible_v<T>)
		T take();

	private:
		template <typename T>
		static void destroy(const void* data) noexcept;

		void reset() noexcept;

		void (*release_)(const void*) noexcept = nullptr;
	};

	// Use braces for named messages so a temporary Payload lives as long as the message.
	class Message
	{
	public:
		using ReplyTarget = std::variant<std::nullptr_t, void (*)(const Message&), std::reference_wrapper<const IEvent>>;

		Message() = default;
		Message(std::string identifier, const type::Payload& payload = {}, ReplyTarget callback = {});

		std::string Identifier;
		// The payload is borrowed. Use it and reply only during synchronous delivery.
		type::Payload Payload{};
		// A named Event is borrowed for the duration of the request.
		ReplyTarget Callback{};

		// Declaring move assignment also disables copying and move construction, keeping Message an aggregate.
		// The forwarding constructor now handles brace initialization and makes Message non-aggregate.
		Message& operator=(Message&&) = delete;
	};

} // namespace type

} // namespace amb

#include "detail/types.inl"
