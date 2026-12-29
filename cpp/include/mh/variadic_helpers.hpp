#pragma once

#include <cstddef>
#include <functional>
#include <tuple>
#include <type_traits>
#include <utility>

namespace mh
{
	template<std::size_t I, typename... Types>
	using get_type = std::tuple_element_t<I, std::tuple<Types...>>;

	// Like std::get, return a reference. Selecting a temporary does not extend its lifetime.
	template<std::size_t I, typename... Types>
	constexpr decltype(auto) get_value(Types&&... values) noexcept
	{
		return std::get<I>(std::forward_as_tuple(std::forward<Types>(values)...));
	}

	// Visit in argument order. The index is an integral constant, usable with if constexpr.
	template<typename F, typename... Types>
	constexpr void for_each_value(F&& visitor, Types&&... values)
	{
		[&]<std::size_t... I>(std::index_sequence<I...>)
		{
			(static_cast<void>(std::invoke(visitor, std::integral_constant<std::size_t, I>{},
				std::forward<Types>(values))), ...);
		}(std::index_sequence_for<Types...>{});
	}

	// A type_identity<T> tag lets the visitor inspect T without constructing it.
	template<typename... Types, typename F>
	constexpr void for_each_type(F&& visitor)
	{
		for_each_value(std::forward<F>(visitor), std::type_identity<Types>{}...);
	}
}
