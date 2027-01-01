#pragma once

#include <cstddef>
#include <functional>
#include <tuple>
#include <type_traits>
#include <utility>

namespace mh
{
	namespace detail::variadic_helpers_hpp
	{
		template<std::size_t I, typename... Types>
		requires (I < sizeof...(Types))
		struct get_type_impl
		{
			using type = std::tuple_element_t<I, std::tuple<Types...>>;
		};

		template<typename F, typename Seq, typename... Types>
		inline constexpr bool is_for_each_invocable_v = false;

		template<typename F, std::size_t... I, typename... Types>
		inline constexpr bool is_for_each_invocable_v<F, std::index_sequence<I...>, Types...> =
			(std::is_invocable_v<F&, std::integral_constant<std::size_t, I>, Types&&> && ...);

		template<typename F, typename Seq, typename... Types>
		inline constexpr bool is_for_each_nothrow_invocable_v = false;

		template<typename F, std::size_t... I, typename... Types>
		inline constexpr bool is_for_each_nothrow_invocable_v<F, std::index_sequence<I...>, Types...> =
			(std::is_nothrow_invocable_v<F&, std::integral_constant<std::size_t, I>, Types&&> && ...);

		template<typename F, std::size_t... I, typename... Types>
		constexpr void for_each_value_impl([[maybe_unused]] F& visitor, std::index_sequence<I...>, Types&&... values)
			noexcept((std::is_nothrow_invocable_v<F&, std::integral_constant<std::size_t, I>, Types&&> && ...))
		{
			(static_cast<void>(std::invoke(visitor, std::integral_constant<std::size_t, I>{},
				std::forward<Types>(values))), ...);
		}
	}

	template<std::size_t I, typename... Types>
	using get_type = typename detail::variadic_helpers_hpp::get_type_impl<I, Types...>::type;

	// Like std::get, return a reference. Selecting a temporary does not extend its lifetime.
	template<std::size_t I, typename... Types>
	requires (I < sizeof...(Types))
	[[nodiscard]] constexpr decltype(auto) get_value(Types&&... values) noexcept
	{
		return std::get<I>(std::forward_as_tuple(std::forward<Types>(values)...));
	}

	// Visit in argument order. The index is an integral constant, usable with if constexpr.
	template<typename F, typename... Types>
	requires detail::variadic_helpers_hpp::is_for_each_invocable_v<F, std::index_sequence_for<Types...>, Types...>
	constexpr void for_each_value(F&& visitor, Types&&... values)
		noexcept(detail::variadic_helpers_hpp::is_for_each_nothrow_invocable_v<
			F, std::index_sequence_for<Types...>, Types...>)
	{
		detail::variadic_helpers_hpp::for_each_value_impl(
			visitor, std::index_sequence_for<Types...>{}, std::forward<Types>(values)...);
	}

	// A type_identity<T> tag lets the visitor inspect T without constructing it.
	template<typename... Types, typename F>
	requires detail::variadic_helpers_hpp::is_for_each_invocable_v<
		F, std::index_sequence_for<Types...>, std::type_identity<Types>...>
	constexpr void for_each_type(F&& visitor)
		noexcept(detail::variadic_helpers_hpp::is_for_each_nothrow_invocable_v<
			F, std::index_sequence_for<Types...>, std::type_identity<Types>...>)
	{
		::mh::for_each_value(std::forward<F>(visitor), std::type_identity<Types>{}...);
	}
}
