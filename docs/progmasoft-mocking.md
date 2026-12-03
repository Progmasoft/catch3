<a id="top"></a>

# Mocking

`<Progmasoft/Catch3/Mock.hpp>` replaces a dependency of the code under test
with a mock that checks how it is called. Mocks report through Catch's
assertion path: an unexpected call, a call out of order and an unmet
expectation fail the test case that owns the mock, at the line that declared
the expectation, in every report the runner writes.

```cpp
#include <Progmasoft/Catch3/Mock.hpp>
#include <Progmasoft/Catch3/TestMacros.hpp>

class Store
{
public:
    virtual ~Store() = default;
    virtual int Get(const std::string &key) const = 0;
    virtual void Put(const std::string &key, int value) = 0;
};

class MockStore final : public Store
{
public:
    CATCH3_MOCK_METHOD(int, Get, (const std::string &), const override);
    CATCH3_MOCK_METHOD(void, Put, (const std::string &, int), override);
};

TEST_CASE("A score goes up by one")
{
    MockStore store;
    CATCH3_EXPECT_CALL(store.GetMock)("ada").Returns(41);
    CATCH3_EXPECT_CALL(store.PutMock)("ada", 42);

    AddPoint(store, "ada");
}
```

A mock verifies itself in its destructor, so nothing has to be called at the
end of the test case. When the test case is already being left by a failure or
a skip, the expectations it did not reach are not reported on top of it.
`Verify()` checks the expectations earlier and forgets them, for a test case
that goes on with new ones.

With the amalgamated files, `catch_amalgamated.hpp` holds all of this.

## Declaring mocks

`CATCH3_MOCK_METHOD(result, name, (types), specifiers)` declares the member
function `name` and the mock `nameMock` beside it. The specifiers are whatever
follows the parameters: `const`, `noexcept`, `override`. Up to 8 parameters are
supported, and a type with a comma in it, such as `std::map<std::string, int>`,
needs an alias.

Overloads need mocks with names of their own:

```cpp
CATCH3_MOCK_OVERLOAD(void, Put, PutOne, (const std::string &, int), override);
CATCH3_MOCK_OVERLOAD(void, Put, PutAll, (const Scores &), override);
```

`CATCH3_MOCK_FUNCTION(name, signature)` declares a `MockFunction` on its own.

## Setting expectations

`CATCH3_EXPECT_CALL(mock)(arguments...)` expects one call. Without arguments it
accepts any arguments; otherwise each parameter takes one of these:

| Written as | Accepts |
| --- | --- |
| a value | what compares equal to it; strings compare by value, also as `const char *`, and integers by value whatever their types, so 256 never accepts an `unsigned char` |
| a Catch matcher, such as `StartsWith("a")` | what the matcher accepts |
| `Any` | anything |
| `Where(predicate, "description")` | what the predicate accepts |

A composition such as `StartsWith("a") && EndsWith("z")` refers to temporaries
that are gone when the mock is called, and Catch's vector matchers, such as
`Equals(vector)`, refer to their vector. Neither compiles here; put them in a
`Where`. A matcher of your own has to hold what it compares with.

The result of `CATCH3_EXPECT_CALL` takes these, in any order:

| Member | Meaning |
| --- | --- |
| `Times(n)`, `Between(a, b)`, `AtLeast(n)`, `AtMost(n)`, `AnyTimes()`, `Never()` | how many calls it wants; one by default, or as `WillOnce` and `WillRepeatedly` say |
| `Returns(value)` | the result of each call; a type that cannot be copied moves out on the first one, and a reference result refers to `value` |
| `Does(action)` | runs `action` with the arguments, and returns what it returns; it keeps its state between calls |
| `Throws(exception)` | throws `exception` from each call |
| `WillOnce(action)` | answers the next call with `action`: the first `WillOnce` the first call, and so on |
| `WillRepeatedly(action)` | answers every call after the `WillOnce` ones; the same as `Does` |
| `RetiresOnSaturation()` | once it has all its calls, it takes no more and lets them go on to other expectations |
| `InSequence(sequence)` | see below |

An action is a function of the call's arguments, or one of the
[composable actions](#actions). Without `Times` or its siblings, n `WillOnce`
want exactly n calls, and with `WillRepeatedly` at least n; `WillRepeatedly`
alone wants any number. A `Times` given explicitly wins, in whatever order it
is written, and a call past the `WillOnce` actions takes `WillRepeatedly`, then
the default action.

Calls go to the first expectation, in declaration order, that accepts them
and can take another call, so a saturated expectation already lets calls go on
to the ones after it; declare the particular expectation before the general
one:

```cpp
CATCH3_EXPECT_CALL(store.GetMock)("ada").WillOnce(Return(41)).RetiresOnSaturation();
CATCH3_EXPECT_CALL(store.GetMock)(Any).WillRepeatedly(Return(0));
```

What `RetiresOnSaturation` changes is a call that nothing after it takes: from
a saturated expectation that is one too many calls; from a retired one it is an
unexpected call, as if the expectation were not there. (GoogleMock tries the
newest expectation first, which is why retiring matters more there.)

A call goes to the first expectation, in the order they were declared, that
accepts its arguments and can take another call. A call none of them accepts
fails the test case and returns a value-initialized result. So does a call they
accept when all of them are used up. An expectation with no `Returns`, `Does` or
`Throws` takes the mock's [default action](#default-actions) for the call, and
without one returns a value-initialized result. When the result cannot be made
that way, a reference for example, the test case ends there. A `noexcept`
function cannot leave the test case that way, so such a call ends the process.

A mock with no expectation at all is strict: a call of it fails the test case.
An expectation with `AnyTimes()` allows calls that do not matter to the test,
and a [nice or naggy mock](#nice-naggy-and-strict-mocks) allows every call of
a function nothing was expected of.

## Default actions

`CATCH3_ON_CALL(mock)(arguments...)` sets what the mock does for calls whose
arguments match, when nothing more particular says. The arguments are written
as for `CATCH3_EXPECT_CALL`, and it takes `Returns`, `Does`, `Throws` or
`WillByDefault(action)`:

```cpp
CATCH3_ON_CALL(store.GetMock)(Any).Returns(0);
CATCH3_ON_CALL(store.GetMock)(StartsWith("admin")).Throws(Denied{});
CATCH3_EXPECT_CALL(store.GetMock)("ada").Times(2);   // returns 0 twice
```

A default is used by an expectation without an action of its own, and by a
call of a nice or naggy mock that no expectation is set for. Of the defaults
that match a call, the one declared last wins. A default expects nothing and is
never verified, and `Verify()` keeps the defaults while it forgets the
expectations.

## Actions

`<Progmasoft/Catch3/MockActions.hpp>`, which `Mock.hpp` includes, holds actions
in `Progmasoft::Catch3::Actions` that compose. Each takes the arguments of the
call it answers, and each fits `WillOnce`, `WillRepeatedly`, `Does` and
`WillByDefault`:

| Action | Does |
| --- | --- |
| `Return(value)` | returns `value`, converted to the result; a type that cannot be copied moves out once |
| `ReturnRef(object)` | returns a reference to `object`, which has to outlive the mock |
| `ReturnArg<N>()` | returns a copy of argument `N` |
| `ReturnPointee(pointer)` | returns what `pointer` points to when the call comes |
| `ReturnNew<T>(arguments...)` | returns `new T(arguments...)`, a new object each call |
| `Invoke(function)`, `Invoke(object, &Class::Method)` | calls it with the arguments and returns what it returns |
| `InvokeWithoutArgs(function)` | calls it with no arguments |
| `Throw(exception)` | throws `exception` |
| `SetArgPointee<N>(value)` | sets what argument `N`, a pointer, points to |
| `SetArgReferee<N>(value)` | sets argument `N`, a non-const reference |
| `SaveArg<N>(pointer)`, `SaveArgPointee<N>(pointer)` | stores argument `N`, or what it points to, in `*pointer` |
| `Assign(pointer, value)` | sets `*pointer` to `value` |
| `DoAll(action..., last)` | runs every action in order and returns what `last` returns |
| `IgnoreResult(action)` | runs `action` and drops its result |
| `WithArg<N>(action)`, `WithArgs<N...>(action)`, `WithoutArgs(action)` | runs `action` with only those arguments, in that order, or none |

```cpp
using namespace Progmasoft::Catch3::Actions;

CATCH3_EXPECT_CALL(file.ReadMock)(Any, Any)
    .WillOnce(DoAll(SetArgReferee<1>(Bytes{ 1, 2 }), Return(true)))
    .WillOnce(Throw(IoError("disk gone")));
```

A mock that returns a reference needs an action that returns one, such as
`ReturnRef`; anything else is refused when it compiles. A mock of a void
function drops what its action returns. Steps of `DoAll` before the last see
the arguments as they are; the last may move them.

## Nice, naggy and strict mocks

A call of a function nothing was expected of, one with no expectation at all,
is an uninteresting call. How a mock takes it is its strictness:

| Mock | An uninteresting call |
| --- | --- |
| `StrictMock<MockStore>`, and every mock not wrapped | fails the test case, as described above |
| `NaggyMock<MockStore>` | warns, then answers with the default action |
| `NiceMock<MockStore>` | answers with the default action, silently |

```cpp
NiceMock<MockStore> store;
CATCH3_ON_CALL(store.GetMock)(Any).Returns(1);
CATCH3_EXPECT_CALL(store.PutMock)("ada", 2);

AddPoint(store, "ada");   // Get is uninteresting: allowed, returns 1
```

Strictness covers uninteresting calls only. A call of a function that has
expectations, none of which takes it, fails whatever the strictness, and so do
unmet expectations and calls out of order. Without a default an allowed call
returns a value-initialized result; one whose result cannot be made that way
ends the test case, which says to give it a `CATCH3_ON_CALL`.

The wrappers derive from the mock class, so it cannot be `final`, and they take
its constructor arguments. They apply to the mocks the class holds as it is
constructed; mocks made elsewhere stay strict. A naggy warning is a passed
result: the runner records it with `--success`, like Catch's `WARN`. A
`MockFunction` on its own, such as one of `CATCH3_MOCK_FUNCTION`, takes
`SetStrictness(MockStrictness::Nice)`, `Naggy` or `Strict`.

## Non-virtual functions

A mock overrides nothing that is not virtual, so code that calls a non-virtual
function reaches the mock only if it is written against the type it calls. Code
under test that takes its dependency as a template parameter gets the real
type in production and the mock in the test; the mock declares the same
functions without `override`:

```cpp
class Clock
{
public:
    long Now() const;   // not virtual
};

class MockClock
{
public:
    CATCH3_MOCK_METHOD(long, Now, (), const);
};

template<typename AnyClock>
long Elapsed(const AnyClock &clock, long start)
{
    return clock.Now() - start;
}

TEST_CASE("Elapsed time")
{
    MockClock clock;
    CATCH3_EXPECT_CALL(clock.NowMock)().Returns(50L);
    CHECK(Elapsed(clock, 20) == 30);
}
```

Everything else is the same as for virtual functions: expectations, defaults,
sequences and strictness. The mock class has no base, so nothing follows its
parameters but `const` or `noexcept`. A free function or a static member
function is reached through a [seam](#free-functions) instead.

## Sequences

Expectations in a `Sequence` have to be met in the order they were declared in,
across mocks:

```cpp
Sequence order;
CATCH3_EXPECT_CALL(file.OpenMock)().InSequence(order);
CATCH3_EXPECT_CALL(file.WriteMock)(Any).AtLeast(1).InSequence(order);
CATCH3_EXPECT_CALL(log.FlushMock)().InSequence(order);
```

A step that is passed takes no more calls. A step reached before the ones ahead
of it have their calls fails the test case and names them.

## Free functions

Code that reaches a free function through a seam, a `std::function` or a
function pointer it calls through, can be pointed at a mock. `ScopedSeam` puts
the seam back at the end of its scope:

```cpp
CATCH3_MOCK_FUNCTION(clock, long());
CATCH3_EXPECT_CALL(clock)().Returns(50L);

const ScopedSeam seam(clockSeam, clock.AsFunction());
CHECK(SecondsSince(20) == 30);
```

The mock has to outlive what `AsFunction` returns. A function pointer can only
take a function without state, so it reaches a mock of static lifetime through
one.

## Threads

Mocks count and order calls correctly when several threads call them. Reports
go through Catch's assertions, which are not safe across threads unless
`CATCH_CONFIG_EXPERIMENTAL_THREAD_SAFE_ASSERTIONS` is set, so a failure in a
thread other than the test's needs that setting.

Outside of a test case, such as in the destructor of a global, there is nothing
to fail: failures go to standard error.
