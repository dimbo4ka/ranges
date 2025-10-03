#include <processing.h>
#include <expected>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

TEST(AdditionalAdapters, TakeTwo) {
    std::vector<int> input = {1, 2, 3, 4, 5};
    auto flow = AsDataFlow(input) | Take(2);
    ASSERT_THAT(flow, ::testing::ElementsAre(1, 2));
}

TEST(AdditionalAdapters, TakeThree) {
    std::vector<int> input = {1, 2, 3, 4, 5};
    auto flow = AsDataFlow(input) | Take(3);
    ASSERT_THAT(flow, ::testing::ElementsAre(1, 2, 3));
}

TEST(AdditionalAdapters, SKipTwo) {
    std::vector<int> input = {1, 2, 3, 4, 5};
    auto flow = AsDataFlow(input) | Skip(2);
    ASSERT_THAT(flow, ::testing::ElementsAre(3, 4, 5));
}

TEST(AdditionalAdapters, SkipThree) {
    std::vector<int> input = {1, 2, 3, 4, 5};
    auto flow = AsDataFlow(input) | Skip(3);
    ASSERT_THAT(flow, ::testing::ElementsAre(4, 5));
}

TEST(AdditionalAdapters, EnumerateByNumbers) {
    std::vector<int> input = {1, 2, 3, 4, 5};
    auto flow = AsDataFlow(input) | Enumerate();
    ASSERT_THAT(flow, ::testing::ElementsAre(
        std::make_pair(0uz, 1),
        std::make_pair(1uz, 2),
        std::make_pair(2uz, 3),
        std::make_pair(3uz, 4),
        std::make_pair(4uz, 5)
    ));
}

TEST(AdditionalAdapters, EnumerateByStrings) {
    std::vector<std::string> input = {
        "Sasha",
        "Dima",
        "Ksusha"
    };
    auto flow = AsDataFlow(input) | Enumerate();
    ASSERT_THAT(flow, ::testing::ElementsAre(
        std::make_pair(0uz, "Sasha"),
        std::make_pair(1uz, "Dima"),
        std::make_pair(2uz, "Ksusha")
    ));
}

TEST(AdditionalAdapters, NumbersAsSet) {
    std::vector<int> input = {17, 23, 17, 190, 190, 190, 1, 2, 3, 4, 17};
    auto flow = AsDataFlow(input) | AsSet();
    ASSERT_THAT(flow, ::testing::ElementsAre(17, 23, 190, 1, 2, 3, 4));
}

TEST(AdditionalAdapters, StringsAsSet) {
    std::vector<std::string> input = {
        "ITMO",
        "ITMO",
        "MIPT",
        "ITMO",
        "MIPT",
        "MIPT",
        "ITMO"
    };
    auto flow = AsDataFlow(input) | AsSet();
    ASSERT_THAT(flow, ::testing::ElementsAre("ITMO", "MIPT"));
}

TEST(AdditionalAdapters, CounfIfEven) {
    std::vector<int> input = {1, 2, 3, 4, -1, 5};
    std::size_t size = AsDataFlow(input) | CountIf([](int x) { return x % 2 == 0; });
    ASSERT_EQ(size, 2);
}

TEST(AdditionalAdapters, CounfIfOdd) {
    std::vector<int> input = {1, 2, 3, 4, -1, 5};
    std::size_t size = AsDataFlow(input) | CountIf([](int x) { return x % 2 != 0; });
    ASSERT_EQ(size, 4);
}

TEST(AdditionalAdapters, DropErrors) {
    std::vector<int> input = {6, 5, 4, 3, 2, 1, 6, 7};
    auto flow = AsDataFlow(input) 
                | Transform([](int x) -> std::expected<int, std::string> { 
                    if (x > 4) return x;
                    return std::unexpected{"Bad number"};
                }) | DropErrors();
    ASSERT_THAT(flow, ::testing::ElementsAre(6, 5, 6, 7));
}

TEST(AdditionalAdapters, DropExpected) {
    std::vector<int> input = {6, 5, 4, 3, 2, 1, 6, 7};
    auto flow = AsDataFlow(input) 
                | Transform([](int x) -> std::expected<int, std::string> { 
                    if (x > 2) return x;
                    return std::unexpected{"Bad number"};
                }) | DropExpected();
    ASSERT_THAT(flow, ::testing::ElementsAre("Bad number", "Bad number"));
}

TEST(AdditionalAdapters, DropByChunk1) {
    std::vector<int> input = {1, 2, 3, 4, 5};
    auto flow = AsDataFlow(input) | Chunk(2);
    ASSERT_THAT(flow, ::testing::ElementsAre(
        std::vector{1, 2},
        std::vector{3, 4},
        std::vector{5}
    ));
}

TEST(AdditionalAdapters, DropByChunk2) {
    std::vector<int> input = {1, 2, 3, 4, 5, 6};
    auto flow = AsDataFlow(input) | Chunk(3);
    ASSERT_THAT(flow, ::testing::ElementsAre(
        std::vector{1, 2, 3},
        std::vector{4, 5, 6}
    ));
}

TEST(AdditionalAdapters, ZipFlowsWithEqualSizes) {
    std::vector<int> input1 = {4, 3, 2, 1};
    std::vector<int> input2 = {1, 2, 3, 4};
    auto flow = AsDataFlow(input1) | Zip(AsDataFlow(input2));
    ASSERT_THAT(flow, ::testing::ElementsAre(
        Zipped<int, int>(4, 1),
        Zipped<int, int>(3, 2),
        Zipped<int, int>(2, 3),
        Zipped<int, int>(1, 4)
    ));  
}

TEST(AdditionalAdapters, ZipFlowsWithNotEqualSizes1) {
    std::vector<int> input1 = {4, 3, 2, 1, 0};
    std::vector<int> input2 = {1, 2, 3, 4};
    auto flow = AsDataFlow(input1) | Zip(AsDataFlow(input2));
    ASSERT_THAT(flow, ::testing::ElementsAre(
        Zipped<int, int>(4, 1),
        Zipped<int, int>(3, 2),
        Zipped<int, int>(2, 3),
        Zipped<int, int>(1, 4),
        Zipped<int, int>(0, std::nullopt)
    ));  
}

TEST(AdditionalAdapters, ZipFlowsWithNotEqualSizes2) {
    std::vector<int> input1 = {4, 3, 2, 1};
    std::vector<int> input2 = {1, 2, 3, 4, 5};
    auto flow = AsDataFlow(input1) | Zip(AsDataFlow(input2));
    ASSERT_THAT(flow, ::testing::ElementsAre(
        Zipped<int, int>(4, 1),
        Zipped<int, int>(3, 2),
        Zipped<int, int>(2, 3),
        Zipped<int, int>(1, 4),
        Zipped<int, int>(std::nullopt, 5)
    ));  
}
