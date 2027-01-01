#include "mh/variadic_helpers.hpp"

#include <catch2/catch_all.hpp>

#include <cstddef>
#include <functional>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

#include "last_include.hpp"

namespace
{
	struct Incomplete;

	struct Abstract
	{
		virtual ~Abstract() = default;
		virtual int value() const = 0;
	};

	struct Concrete : Abstract
	{
		int value() const override { return 42; }
	};

	struct Immovable
	{
		int x;
		constexpr explicit Immovable(int v) : x(v) {}
		Immovable(const Immovable&) = delete;
		Immovable(Immovable&&) = delete;
		Immovable& operator=(const Immovable&) = delete;
		Immovable& operator=(Immovable&&) = delete;
	};

	struct DeletedComma
	{
		template<typename T>
		void operator,(T&&) const = delete;
	};

	struct MoveOnlyVisitor
	{
		std::unique_ptr<int> mult;
		int* total;

		void operator()(auto, int v)
		{
			*total += (*mult) * v;
			*mult *= 10;
		}
	};

	struct ConstVisitor
	{
		int* total;

		void operator()(auto, int v) const noexcept
		{
			*total += v;
		}
	};

	void sample_function() noexcept {}

	int g_fn_ptr_total = 0;
	void fn_ptr_visitor(std::size_t idx, int v) noexcept
	{
		g_fn_ptr_total += static_cast<int>(idx + 1) * v;
	}

	template<std::size_t I, typename... Ts>
	concept HasGetType = requires { typename mh::get_type<I, Ts...>; };

	template<std::size_t I, typename... Ts>
	concept HasGetValue = requires(Ts&&... ts) { mh::get_value<I>(std::forward<Ts>(ts)...); };

	template<typename F, typename... Ts>
	concept CanForEachValue = requires(F&& f, Ts&&... ts)
	{
		mh::for_each_value(std::forward<F>(f), std::forward<Ts>(ts)...);
	};

	template<typename F, typename... Ts>
	concept CanForEachType = requires(F&& f)
	{
		mh::for_each_type<Ts...>(std::forward<F>(f));
	};
}

namespace variadic_helpers_adl_test
{
	struct Tag {};

	template<typename F, typename... Args>
	void for_each_value(F&&, Args&&...) = delete;
}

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

TEST_CASE("get_type handles special and non-constructible types", "[variadic_helpers]")
{
	STATIC_REQUIRE(std::is_same_v<mh::get_type<0, void, int>, void>);
	STATIC_REQUIRE(std::is_same_v<mh::get_type<1, int, const void>, const void>);
	STATIC_REQUIRE(std::is_same_v<mh::get_type<0, int&&, int&>, int&&>);
	STATIC_REQUIRE(std::is_same_v<mh::get_type<1, int&&, const int&&>, const int&&>);
	STATIC_REQUIRE(std::is_same_v<mh::get_type<0, int[], int[3]>, int[]>);
	STATIC_REQUIRE(std::is_same_v<mh::get_type<1, int[], int[3]>, int[3]>);
	STATIC_REQUIRE(std::is_same_v<mh::get_type<0, void(int), void() const>, void(int)>);
	STATIC_REQUIRE(std::is_same_v<mh::get_type<1, void(int), void() const>, void() const>);
	STATIC_REQUIRE(std::is_same_v<mh::get_type<0, Incomplete, Abstract>, Incomplete>);
	STATIC_REQUIRE(std::is_same_v<mh::get_type<1, Incomplete, Abstract>, Abstract>);
}

TEST_CASE("get_value preserves exact value categories, identity, and noexcept", "[variadic_helpers]")
{
	int lval = 10;
	const int clval = 20;
	volatile int vlval = 30;
	int arr[3] = { 1, 2, 3 };
	Concrete concrete;
	Abstract& abstractRef = concrete;
	auto refWrap = std::ref(lval);

	STATIC_REQUIRE(std::is_same_v<decltype(mh::get_value<0>(lval, clval)), int&>);
	STATIC_REQUIRE(std::is_same_v<decltype(mh::get_value<1>(lval, clval)), const int&>);
	STATIC_REQUIRE(std::is_same_v<decltype(mh::get_value<0>(1, 2)), int&&>);
	STATIC_REQUIRE(std::is_same_v<decltype(mh::get_value<0>(std::move(clval), 2)), const int&&>);
	STATIC_REQUIRE(std::is_same_v<decltype(mh::get_value<0>(vlval, 2)), volatile int&>);
	STATIC_REQUIRE(std::is_same_v<decltype(mh::get_value<0>(arr, 2)), int(&)[3]>);
	STATIC_REQUIRE(std::is_same_v<decltype(mh::get_value<0>(sample_function, 2)), void(&)() noexcept>);
	STATIC_REQUIRE(std::is_same_v<decltype(mh::get_value<0>(abstractRef, 2)), Abstract&>);
	STATIC_REQUIRE(std::is_same_v<decltype(mh::get_value<0>(refWrap, 2)), std::reference_wrapper<int>&>);
	STATIC_REQUIRE(std::is_same_v<decltype(mh::get_value<0>(std::make_unique<int>(3), lval)), std::unique_ptr<int>&&>);
	STATIC_REQUIRE(noexcept(mh::get_value<0>(lval, 1)));

	CHECK(&mh::get_value<0>(lval, clval) == &lval);
	CHECK(&mh::get_value<1>(lval, clval) == &clval);
	CHECK(&mh::get_value<0>(vlval, 2) == &vlval);
	CHECK(&mh::get_value<0>(arr, 2) == &arr);
	CHECK(&mh::get_value<0>(sample_function, 2) == &sample_function);
	CHECK(mh::get_value<0>(abstractRef, 2).value() == 42);
	CHECK(&mh::get_value<0>(refWrap, 2).get() == &lval);
	CHECK(mh::get_value<0>(Immovable{ 7 }, lval).x == 7);

	constexpr int mutated = []()
	{
		int a = 1;
		int b = 2;
		mh::get_value<1>(a, b) = 99;
		return b;
	}();
	STATIC_REQUIRE(mutated == 99);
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

TEST_CASE("for_each_type handles incomplete, abstract, function, array, and ADL-hostile types", "[variadic_helpers]")
{
	std::size_t calls = 0;
	mh::for_each_type<Incomplete, Abstract, void(), int[], int&&, variadic_helpers_adl_test::Tag>(
		[&]<std::size_t I, typename T>(std::integral_constant<std::size_t, I>, std::type_identity<T>)
		{
			CHECK(I == calls);
			++calls;
		});
	CHECK(calls == 6);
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

TEST_CASE("for_each_value handles ordering, stateful/const/fn-ptr visitors, comma operator, and exceptions", "[variadic_helpers]")
{
	std::vector<std::pair<std::size_t, int>> visited;
	mh::for_each_value([&](auto index, int v)
	{
		visited.emplace_back(index, v);
	}, 10, 20, 30, 40);
	REQUIRE(visited.size() == 4);
	CHECK(visited[0] == std::pair<std::size_t, int>{ 0, 10 });
	CHECK(visited[1] == std::pair<std::size_t, int>{ 1, 20 });
	CHECK(visited[2] == std::pair<std::size_t, int>{ 2, 30 });
	CHECK(visited[3] == std::pair<std::size_t, int>{ 3, 40 });

	// Mutable rvalue lambda and move-only visitor must not be moved-from across iterations
	int moveOnlyTotal = 0;
	mh::for_each_value(MoveOnlyVisitor{ std::make_unique<int>(1), &moveOnlyTotal }, 1, 2, 3);
	CHECK(moveOnlyTotal == 321);

	int mutableTotal = 0;
	mh::for_each_value([mult = 1, &mutableTotal](auto, int v) mutable
	{
		mutableTotal += mult * v;
		mult *= 10;
	}, 4, 5, 6);
	CHECK(mutableTotal == 654);

	// Const lvalue visitor
	int constTotal = 0;
	const ConstVisitor constVisitor{ &constTotal };
	mh::for_each_value(constVisitor, 1, 2, 3);
	CHECK(constTotal == 6);

	// Function pointer and function reference visitors (via std::invoke)
	g_fn_ptr_total = 0;
	mh::for_each_value(&fn_ptr_visitor, 10, 20, 30);
	CHECK(g_fn_ptr_total == 140);
	mh::for_each_value(fn_ptr_visitor, 1, 2);
	CHECK(g_fn_ptr_total == 145);

	// Visitor returning a type with deleted operator, must not break fold expression
	std::size_t commaCalls = 0;
	mh::for_each_value([&](auto, auto) -> DeletedComma
	{
		++commaCalls;
		return {};
	}, 1, 2, 3);
	CHECK(commaCalls == 3);

	// Exception thrown mid-pack stops remaining elements from being visited
	std::vector<std::size_t> beforeThrow;
	CHECK_THROWS_AS(
		mh::for_each_value([&](auto index, int)
		{
			if constexpr (decltype(index)::value == 1)
				throw std::runtime_error("stop");
			beforeThrow.push_back(index);
		}, 1, 2, 3),
		std::runtime_error);
	CHECK(beforeThrow == std::vector<std::size_t>{ 0 });
}

TEST_CASE("for_each_value and for_each_type work in constexpr contexts", "[variadic_helpers]")
{
	constexpr int valueSum = []()
	{
		int sum = 0;
		mh::for_each_value([&](auto index, int v)
		{
			sum += static_cast<int>(decltype(index)::value + 1) * v;
		}, 10, 20, 30);
		mh::for_each_value([&](auto, auto) { sum += 999; });
		return sum;
	}();
	STATIC_REQUIRE(valueSum == 140);

	constexpr std::size_t typeWeightedSize = []()
	{
		std::size_t total = 0;
		mh::for_each_type<char, short, int>([&](auto index, auto type)
		{
			using T = typename decltype(type)::type;
			total += (decltype(index)::value + 1) * sizeof(T);
		});
		mh::for_each_type<>([&](auto, auto) { total += 999; });
		return total;
	}();
	STATIC_REQUIRE(typeWeightedSize == 1 * sizeof(char) + 2 * sizeof(short) + 3 * sizeof(int));
}

TEST_CASE("variadic helpers are SFINAE-friendly and propagate noexcept", "[variadic_helpers]")
{
	STATIC_REQUIRE(HasGetType<0, int>);
	STATIC_REQUIRE(HasGetType<1, int, double>);
	STATIC_REQUIRE_FALSE(HasGetType<1, int>);
	STATIC_REQUIRE_FALSE(HasGetType<0>);

	STATIC_REQUIRE(HasGetValue<0, int>);
	STATIC_REQUIRE(HasGetValue<1, int, double>);
	STATIC_REQUIRE_FALSE(HasGetValue<1, int>);
	STATIC_REQUIRE_FALSE(HasGetValue<0>);

	auto nothrowVisitor = [](auto, auto) noexcept {};
	auto throwingVisitor = [](auto, auto) {};

	STATIC_REQUIRE(CanForEachValue<decltype(nothrowVisitor), int, double>);
	STATIC_REQUIRE_FALSE(CanForEachValue<int, int>);
	STATIC_REQUIRE(CanForEachType<decltype(nothrowVisitor), int, void>);
	STATIC_REQUIRE_FALSE(CanForEachType<int, int>);

	STATIC_REQUIRE(noexcept(mh::for_each_value(nothrowVisitor, 1, 2.0)));
	STATIC_REQUIRE_FALSE(noexcept(mh::for_each_value(throwingVisitor, 1, 2.0)));
	STATIC_REQUIRE(noexcept(mh::for_each_value(throwingVisitor)));

	STATIC_REQUIRE(noexcept(mh::for_each_type<int, void>(nothrowVisitor)));
	STATIC_REQUIRE_FALSE(noexcept(mh::for_each_type<int, void>(throwingVisitor)));
	STATIC_REQUIRE(noexcept(mh::for_each_type<>(throwingVisitor)));
}

TEST_CASE("empty packs never invoke the visitor", "[variadic_helpers]")
{
	int calls = 0;
	const auto count = [&](auto, auto) { ++calls; };
	mh::for_each_type<>(count);
	mh::for_each_value(count);
	CHECK(calls == 0);
}
