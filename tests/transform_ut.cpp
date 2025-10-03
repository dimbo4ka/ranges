#include <format>

#include <numeric>
#include <processing.h>
#include <unordered_map>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

TEST(TransformTest, PowerOfTwo) {
    std::vector<int> input = {1, 2, 3, 4, 5};
    auto result = AsDataFlow(input) | Transform([](int x) { return x * x; }) | AsVector();
    ASSERT_THAT(result, testing::ElementsAre(1, 4, 9, 16, 25));
}

TEST(TransformTest, FromStringToInt) {
    std::vector<std::stringstream> files(2);
    files[0] << "1 2 3 4 5";
    files[1] << "6 7 8 9 10";
    auto result = AsDataFlow(files) | Split(" ") | Transform([](const std::string& str) { return std::stoi(str); }) | AsVector();
    ASSERT_THAT(result, testing::ElementsAre(1, 2, 3, 4, 5, 6, 7, 8, 9, 10));
}

TEST(TransformTest, FormatPair) {
    using StrIntPair = std::pair<std::string, int>;
    std::vector<StrIntPair> input = {
        StrIntPair("name1", 1),
        StrIntPair("name2", 2),
        StrIntPair("name3", 3),
        StrIntPair("name4", 4)
    };
    std::stringstream output;
    AsDataFlow(input) 
        | Transform([](const StrIntPair& pair) {return std::format("{} - {}", pair.first, pair.second);})
        | Write(output, '|');
    ASSERT_EQ(output.str(), "name1 - 1|name2 - 2|name3 - 3|name4 - 4|");
}

TEST(TransformTest, CountIndex) {
    std::vector<std::string> input = {
        "Floyd",
        "Warshall",
        "Djikstra",
        "Bellman",
        "Ford"
    };
    std::size_t counter = 0;
    auto result = 
        AsDataFlow(input)
        | Transform([&counter](const std::string& str){return std::format("{}_{}", str, ++counter);}) 
        | AsVector(); 
    ASSERT_THAT(
        result,
        ::testing::ElementsAre(
            "Floyd_1",
            "Warshall_2",
            "Djikstra_3",
            "Bellman_4",
            "Ford_5")
        );
}

TEST(TransformTest, TrasformByCode) {
    std::unordered_map<int, std::string> codes = {
        {0, ":)"},
        {1, ";)"},
        {3, ":-)"},
        {4, ";-)"},
        {5, "^_^"},
        {6, "^-^"},
        {7, "XD"},
    };
    std::vector<int> input = {7, 0, 1, 6, 5, 3, 4, -1, -2};
    std::stringstream output;
    AsDataFlow(input) 
        | Filter([&codes](int x) {return codes.contains(x);})
        | Transform([&codes](int x) {return codes[x];})
        | Write(output, ' ');
    ASSERT_EQ(output.str(), "XD :) ;) ^-^ ^_^ :-) ;-) ");
}

TEST(TransformTest, AccumulateSum) {
    std::vector<std::stringstream> files(2);
    files[0] << "1 2 3 4 5";
    files[1] << "6 7 8 9 10";
    auto result = AsDataFlow(files) | Split(" ") | Transform([](const std::string& str) { return std::stoi(str); }) | AsVector();
    ASSERT_EQ(std::accumulate(result.begin(), result.end(), 0), 55);
}

TEST(TransformTest, ReverseUnorderedMap) {
    std::unordered_map<std::string, int> input = {
        {"Me", 19},
        {"Mentor", 20},
        {"Baby", 5}
    };
    auto result = 
        AsDataFlow(input) 
        | Transform([](const auto& pair) {return std::pair<int, std::string>(pair.second, pair.first);}) 
        | AsVector();
    ASSERT_THAT(result, ::testing::UnorderedElementsAre(
            std::pair<int, std::string>{19, "Me"},
            std::pair<int, std::string>{20, "Mentor"},
            std::pair<int, std::string>{5, "Baby"}
    ));
}
