#pragma once
#include <cstdint>
#include <map>
#include <memory>
#include <type_traits>
#include <typeinfo>
#include <utility>
#include "../types.hpp"

namespace amb::detail {

// Borrows the destination for one synchronous broadcast.
class ResultSink
{
public:
	explicit ResultSink(std::map<std::uint64_t, type::Result>& results) noexcept
		: context_(&results)
	{
	}

	template <typename T, typename TSave>
	ResultSink(std::type_identity<T>, TSave& save) noexcept
		: context_(std::addressof(save)), expected_(&typeid(T)), write_(&write<T, TSave>)
	{
	}

	template <typename TValue>
	void put(std::uint64_t id, TValue&& value) const
	{
		if (!expected_)
		{
			// Construct the returned Result directly in its map node.
			auto& results = *static_cast<std::map<std::uint64_t, type::Result>*>(context_);
			results.try_emplace(id, std::forward<TValue>(value));
			return;
		}

		using T = std::remove_cvref_t<TValue>;
		if constexpr (std::is_same_v<T, type::Result>)
		{
			if (*expected_ == value.getType()) write_(context_, id, nullptr, &value);
		}
		else if (*expected_ == typeid(T))
		{
			if constexpr (std::is_same_v<TValue, T>)
			{
				write_(context_, id, std::addressof(value), nullptr);
			}
			else
			{
				T copy(std::forward<TValue>(value));
				write_(context_, id, std::addressof(copy), nullptr);
			}
		}
	}

private:
	template <typename T, typename TSave>
	static void write(void* context, std::uint64_t id, void* value, type::Result* result)
	{
		auto& save = *static_cast<TSave*>(context);
		if (result)
		{
			// Only a Result returned by value reaches here. Its stored object is mutable and owned.
			save(id, std::move(const_cast<T&>(result->get<T>())));
		}
		else
		{
			save(id, std::move(*static_cast<T*>(value)));
		}
	}

	void* context_;
	const std::type_info* expected_ = nullptr;
	void (*write_)(void*, std::uint64_t, void*, type::Result*) = nullptr;
};

} // namespace amb::detail
