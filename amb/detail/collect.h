#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <list>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>
#include "result_sink.h"

namespace amb::detail {

template <typename T, typename TDispatch>
T collect(std::type_identity<T>, TDispatch dispatch)
{
	// A failed move must leave any previously accepted value intact.
	std::conditional_t<std::is_nothrow_move_constructible_v<T>, std::optional<T>, std::unique_ptr<T>> value;
	std::uint64_t first = 0;
	auto save = [&](std::uint64_t id, T&& item) {
		if (value && first < id) return;
		if constexpr (std::is_nothrow_move_constructible_v<T>)
			value.emplace(std::move(item));
		else
			value = std::make_unique<T>(std::move(item));
		first = id;
	};
	const ResultSink sink(std::type_identity<T>{}, save);
	dispatch(&sink);
	if (!value) throw std::out_of_range("AMB: no matching return value");
	return std::move(*value);
}

// Keep result order independent of the order in which handlers run.
template <typename T, typename TDispatch>
auto collectOrdered(TDispatch dispatch, std::size_t limit)
{
	std::map<std::uint64_t, T> values;
	if (!limit)
	{
		dispatch(nullptr);
		return values;
	}
	auto save = [&](std::uint64_t id, T&& item) {
		if (values.size() == limit && values.rbegin()->first < id) return;
		values.try_emplace(id, std::move(item));
		if (values.size() > limit) values.erase(std::prev(values.end()));
	};
	const ResultSink sink(std::type_identity<T>{}, save);
	dispatch(&sink);
	return values;
}

template <typename T, std::size_t size, typename TDispatch>
std::array<T, size> collect(std::type_identity<std::array<T, size>>, TDispatch dispatch)
{
	auto values = collectOrdered<T>(dispatch, size);
	if (values.size() != size) throw std::length_error("AMB: too few matching return values for array");
	auto it = values.begin();
	return [&]<std::size_t... indices>(std::index_sequence<indices...>) {
		return std::array<T, size>{ (static_cast<void>(indices), std::move((it++)->second))... };
	}(std::make_index_sequence<size>{});
}

template <typename TContainer, typename TDispatch>
	requires(std::is_same_v<TContainer, std::vector<typename TContainer::value_type, typename TContainer::allocator_type>> ||
			 std::is_same_v<TContainer, std::list<typename TContainer::value_type, typename TContainer::allocator_type>>)
TContainer collect(std::type_identity<TContainer>, TDispatch dispatch)
{
	TContainer output;
	auto values = collectOrdered<typename TContainer::value_type>(dispatch, output.max_size());
	if constexpr (requires { output.reserve(values.size()); }) output.reserve(values.size());
	for (auto& [id, value] : values)
		output.emplace_back(std::move(value));
	return output;
}

} // namespace amb::detail
