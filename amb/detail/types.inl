#pragma once
#include <memory>
#include <utility>

namespace amb {

namespace detail {

	template <typename T>
	bool IContent::is() const noexcept
	{
		return hasValue() && *type_ == typeid(T);
	}

	template <typename T>
	const T& IContent::get() const&
	{
		static_assert(std::is_object_v<T> && !std::is_volatile_v<T>);
		if (!is<T>()) throw std::bad_cast{};
		return *static_cast<const T*>(data_);
	}

} // namespace detail

namespace type {

	template <typename T, typename TValue>
		requires(std::is_lvalue_reference_v<T> && std::is_object_v<TValue> && !std::is_pointer_v<TValue> && !std::is_volatile_v<TValue> && !std::is_base_of_v<detail::IContent, TValue>)
	Payload::Payload(T&& value) noexcept
		: IContent(std::addressof(value), typeid(TValue))
	{
	}

	template <typename T>
		requires(std::is_object_v<T> && !std::is_volatile_v<T> && !std::is_base_of_v<detail::IContent, T>)
	Payload::Payload(T* value) noexcept
		: IContent(value, typeid(T))
	{
	}

	template <typename T>
		requires(!std::is_base_of_v<detail::IContent, std::remove_cvref_t<T>> && !std::is_array_v<std::remove_cvref_t<T>> && std::constructible_from<std::remove_cvref_t<T>, T &&>)
	Result::Result(T&& value)
		: IContent(new std::remove_cvref_t<T>(std::forward<T>(value)), typeid(std::remove_cvref_t<T>)),
		  release_(&destroy<std::remove_cvref_t<T>>)
	{
	}

	template <typename T>
		requires(std::same_as<T, std::remove_cvref_t<T>> && std::is_nothrow_move_constructible_v<T>)
	T Result::take()
	{
		if (!is<T>()) throw std::bad_cast{};
		// Result always allocates a mutable object, even when constructed from a const reference.
		T value(std::move(*static_cast<T*>(const_cast<void*>(data_))));
		reset();
		return value;
	}

	template <typename T>
	void Result::destroy(const void* data) noexcept
	{
		delete static_cast<const T*>(data);
	}

} // namespace type

} // namespace amb
