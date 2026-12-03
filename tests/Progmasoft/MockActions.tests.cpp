// Copyright (c) 2026 Progmasoft.
// SPDX-License-Identifier: LGPL-3.0-or-later

#include <Progmasoft/Catch3/Matchers/String.hpp>
#include <Progmasoft/Catch3/Mock.hpp>
#include <Progmasoft/Catch3/TestMacros.hpp>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{
    using Progmasoft::Catch3::Any;
    using Progmasoft::Catch3::MockFunction;
    using Progmasoft::Catch3::NiceMock;
    using namespace Progmasoft::Catch3::Actions;

    class Reader
    {
    public:
        CATCH3_MOCK_METHOD(bool, Read, (const std::string &, int &));
        CATCH3_MOCK_METHOD(void, Fill, (int *, int));
        CATCH3_MOCK_METHOD(int, Add, (int, int));
        CATCH3_MOCK_METHOD(std::string &, Name, ());
        CATCH3_MOCK_METHOD(std::unique_ptr<int>, Make, ());
        CATCH3_MOCK_METHOD(int *, New, ());
    };

    struct Accumulator
    {
        int total = 0;

        int
        Add(int value)
        {
            total += value;
            return total;
        }
    };
} // namespace

TEST_CASE("WillOnce answers calls in order and sets how many are wanted",
          "[progmasoft][mock][mock-actions]")
{
    Reader reader;
    CATCH3_EXPECT_CALL(reader.AddMock)(Any, Any)
        .WillOnce(Return(1))
        .WillOnce(Return(2))
        .WillOnce(Return(3));
    CHECK(reader.Add(0, 0) == 1);
    CHECK(reader.Add(0, 0) == 2);
    CHECK(reader.Add(0, 0) == 3);
}

TEST_CASE("WillRepeatedly answers every call after the WillOnce ones",
          "[progmasoft][mock][mock-actions]")
{
    Reader reader;
    CATCH3_EXPECT_CALL(reader.AddMock)(Any, Any)
        .WillOnce(Return(10))
        .WillRepeatedly(Invoke([](int a, int b) {
            return a + b;
        }));
    CHECK(reader.Add(1, 1) == 10);
    CHECK(reader.Add(2, 3) == 5);
    CHECK(reader.Add(4, 5) == 9);
}

TEST_CASE("WillRepeatedly alone wants any number of calls",
          "[progmasoft][mock][mock-actions]")
{
    Reader reader;
    CATCH3_EXPECT_CALL(reader.AddMock)(Any, Any).WillRepeatedly(Return(7));
    // Never called is fine too: nothing to verify against.
    reader.AddMock.Verify();
    CATCH3_EXPECT_CALL(reader.AddMock)(Any, Any).WillRepeatedly(Return(7));
    CHECK(reader.Add(0, 0) == 7);
    CHECK(reader.Add(0, 0) == 7);
}

TEST_CASE("Times given explicitly wins over the WillOnce count",
          "[progmasoft][mock][mock-actions]")
{
    Reader reader;
    CATCH3_EXPECT_CALL(reader.AddMock)(Any, Any)
        .Times(3)
        .WillOnce(Return(1))
        .WillRepeatedly(Return(2));
    CHECK(reader.Add(0, 0) == 1);
    CHECK(reader.Add(0, 0) == 2);
    CHECK(reader.Add(0, 0) == 2);
}

TEST_CASE("A retired expectation passes calls on to the next one",
          "[progmasoft][mock][mock-actions]")
{
    Reader reader;
    // The first takes two calls and retires; the rest go to the second.
    CATCH3_EXPECT_CALL(reader.AddMock)(Any, Any)
        .Times(2)
        .WillRepeatedly(Return(1))
        .RetiresOnSaturation();
    CATCH3_EXPECT_CALL(reader.AddMock)(Any, Any).WillRepeatedly(Return(2));
    CHECK(reader.Add(0, 0) == 1);
    CHECK(reader.Add(0, 0) == 1);
    CHECK(reader.Add(0, 0) == 2);
    CHECK(reader.Add(0, 0) == 2);
}

TEST_CASE("DoAll runs every step and returns what the last one returns",
          "[progmasoft][mock][mock-actions]")
{
    Reader reader;
    int saved = 0;
    std::vector<std::string> seen;
    CATCH3_EXPECT_CALL(reader.ReadMock)(Any, Any)
        .WillOnce(DoAll(SetArgReferee<1>(42),
                        SaveArg<1>(&saved),
                        Invoke([&seen](const std::string &key, int &) {
                            seen.push_back(key);
                        }),
                        Return(true)))
        .WillOnce(Return(false));
    int value = 0;
    CHECK(reader.Read("a", value));
    CHECK(value == 42);
    CHECK(saved == 42);
    CHECK(seen == std::vector<std::string>{ "a" });
    CHECK_FALSE(reader.Read("b", value));
}

TEST_CASE("Pointer arguments are written and read through",
          "[progmasoft][mock][mock-actions]")
{
    Reader reader;
    int seen = 0;
    int assigned = 0;
    CATCH3_EXPECT_CALL(reader.FillMock)(Any, 5)
        .WillOnce(DoAll(SetArgPointee<0>(9),
                        SaveArgPointee<0>(&seen),
                        Assign(&assigned, 3)));
    int target = 0;
    reader.Fill(&target, 5);
    CHECK(target == 9);
    CHECK(seen == 9);
    CHECK(assigned == 3);
}

TEST_CASE("Arguments can be picked, ignored or left out",
          "[progmasoft][mock][mock-actions]")
{
    Reader reader;
    Accumulator sum;
    int calls = 0;
    CATCH3_EXPECT_CALL(reader.AddMock)(Any, Any)
        .WillOnce(ReturnArg<1>())
        .WillOnce(WithArg<0>(Invoke(&sum, &Accumulator::Add)))
        .WillOnce(WithArgs<1, 0>(Invoke([](int b, int a) {
            return b - a;
        })))
        .WillOnce(DoAll(IgnoreResult(Return(99)),
                        InvokeWithoutArgs([&calls] {
                            return ++calls;
                        })))
        .WillOnce(WithoutArgs(Return(5)));
    CHECK(reader.Add(1, 2) == 2);
    CHECK(reader.Add(4, 0) == 4);
    CHECK(reader.Add(1, 10) == 9);
    CHECK(reader.Add(0, 0) == 1);
    CHECK(reader.Add(0, 0) == 5);
}

TEST_CASE("References, pointees, new objects and moves come back",
          "[progmasoft][mock][mock-actions]")
{
    Reader reader;
    std::string name = "ada";
    int counter = 3;
    CATCH3_EXPECT_CALL(reader.NameMock)().WillOnce(ReturnRef(name));
    CATCH3_EXPECT_CALL(reader.AddMock)(Any, Any)
        .WillOnce(ReturnPointee(&counter));
    CATCH3_EXPECT_CALL(reader.NewMock)().WillOnce(ReturnNew<int>(8));
    CATCH3_EXPECT_CALL(reader.MakeMock)().WillOnce(
        Return(std::make_unique<int>(6)));
    CHECK(&reader.Name() == &name);
    counter = 4;
    CHECK(reader.Add(0, 0) == 4);
    const std::unique_ptr<int> made{ reader.New() };
    CHECK(*made == 8);
    CHECK(*reader.Make() == 6);
}

TEST_CASE("Throw throws from the call, also as the last step of DoAll",
          "[progmasoft][mock][mock-actions]")
{
    Reader reader;
    int saved = 0;
    CATCH3_EXPECT_CALL(reader.AddMock)(Any, Any)
        .WillOnce(Throw(std::runtime_error("one")))
        .WillOnce(DoAll(SaveArg<0>(&saved), Throw(std::logic_error("two"))));
    CHECK_THROWS_AS(reader.Add(1, 0), std::runtime_error);
    CHECK_THROWS_AS(reader.Add(2, 0), std::logic_error);
    CHECK(saved == 2);
}

TEST_CASE("WillByDefault takes composed actions",
          "[progmasoft][mock][mock-actions]")
{
    NiceMock<Reader> reader;
    CATCH3_ON_CALL(reader.ReadMock)(Any, Any)
        .WillByDefault(DoAll(SetArgReferee<1>(1), Return(true)));
    int value = 0;
    CHECK(reader.Read("x", value));
    CHECK(value == 1);
}

TEST_CASE("A mock function takes the actions too",
          "[progmasoft][mock][mock-actions]")
{
    MockFunction<int(int)> twice{ "twice" };
    CATCH3_EXPECT_CALL(twice)(Any).WillRepeatedly(Invoke([](int value) {
        return value * 2;
    }));
    CHECK(twice(21) == 42);
}
