#include "mh/variadic_helpers.hpp"

#include <catch2/catch_all.hpp>

#include <memory>
#include <type_traits>

#include "last_include.hpp"

TEST_CASE("get_type and get_value preserve references", "[variadic_helpers]")
{
	STATIC_REQUIRE(std::is_same_v<mh::get_type<1, double, const int&, void>, const int&>);
	STATIC_REQUIRE(mh::get_value<2>(1, 2, 3) == 3);

	int value = 1;
	mh::get_value<1>(false, value) = 2;
	CHECK(value == 2);

	auto ptr = mh::get_value<0>(std::make_unique<int>(3), value);
	CHECK(*ptr == 3);
}

TEST_CASE("for_each_type visits types that cannot be constructed", "[variadic_helpers]")
{
	std::size_t calls = 0;
	mh::for_each_type<void, int&, const int>([&](auto index, auto type)
	{
		using expected = mh::get_type<decltype(index)::value, void, int&, const int>;
		STATIC_REQUIRE(std::is_same_v<typename decltype(type)::type, expected>);
		CHECK(index == calls);
		++calls;
	});
	CHECK(calls == 3);
}

TEST_CASE("for_each_value visits arguments in order and forwards each one", "[variadic_helpers]")
{
	int value = 0;
	mh::for_each_value([&](auto index, auto&& item)
	{
		if constexpr (decltype(index)::value == 0)
			item = 5;
		else
		{
			auto ptr = std::forward<decltype(item)>(item);
			value += *ptr;
		}
	}, value, std::make_unique<int>(7));
	CHECK(value == 12);
}

TEST_CASE("empty packs never invoke the visitor", "[variadic_helpers]")
{
	int calls = 0;
	const auto count = [&](auto, auto) { ++calls; };
	mh::for_each_type<>(count);
	mh::for_each_value(count);
	CHECK(calls == 0);
}
