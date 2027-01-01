#include "types.hpp"
#include <utility>

namespace amb {

namespace detail {

	IContent::IContent(const void* data, const std::type_info& type) noexcept
		: data_(data), type_(&type)
	{
	}

	bool IContent::hasValue() const noexcept
	{
		return data_ != nullptr;
	}

	const std::type_info& IContent::getType() const noexcept
	{
		return hasValue() ? *type_ : typeid(void);
	}

} // namespace detail

namespace type {

	Payload::Payload(std::nullptr_t) noexcept {}

	Payload::Payload(const IContent& content) noexcept
		: IContent(content)
	{
	}

	Result::Result(Result&& other) noexcept
	{
		*this = std::move(other);
	}

	Result& Result::operator=(Result&& other) noexcept
	{
		if (this != &other)
		{
			reset();
			data_ = std::exchange(other.data_, nullptr);
			type_ = std::exchange(other.type_, nullptr);
			release_ = std::exchange(other.release_, nullptr);
		}
		return *this;
	}

	Result::~Result()
	{
		reset();
	}

	Payload Result::asPayload() const& noexcept
	{
		return Payload(*this);
	}

	void Result::reset() noexcept
	{
		if (data_) release_(std::exchange(data_, nullptr));
	}

	Message::Message(std::string identifier, const type::Payload& payload, ReplyTarget callback)
		: Identifier(std::move(identifier)), Payload(payload), Callback(std::move(callback))
	{
	}

} // namespace type

} // namespace amb
