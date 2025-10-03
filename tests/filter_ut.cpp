#include <processing.h>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <algorithm>
#include <cctype>

struct Website {
    std::string url;
    std::string extension;
};
std::ostream& operator<<(std::ostream& out, Website site) {
    out << site.url << "." << site.extension;
    return out;
}

TEST(FilterTest, FilterEven) {
    std::vector<int> input = {1, 2, 3, 4, 5};
    auto result = AsDataFlow(input) | Filter([](int x) { return x % 2 == 0; }) | AsVector();
    ASSERT_THAT(result, testing::ElementsAre(2, 4));
}

TEST(FilterTest, FilterUpperCase) {
    std::vector<std::string> input = {"hello", "world", "HELLO", "WORLD"};
    auto result =
        AsDataFlow(input)
            | Filter([](const std::string& x) { return std::all_of(x.begin(), x.end(), [](char c) { return std::isupper(c); }); })
            | AsVector();
    ASSERT_THAT(result, testing::ElementsAre("HELLO", "WORLD"));
}

TEST(FilterTest, FilterLowerCase) {
    std::vector<std::string> input = {"hello", "world", "HELLO", "WORLD"};
    auto result =
        AsDataFlow(input)
            | Filter([](const std::string& x) { return std::all_of(x.begin(), x.end(), [](char c) { return std::islower(c); }); })
            | AsVector();
    ASSERT_THAT(result, testing::ElementsAre("hello", "world"));
}

TEST(FilterTest, FilterPositiveNumbers) {
    std::vector<int> input = {-2, -3, 1, 123, -123, 1015, 100, -1, 0, 1};
    auto result = 
        AsDataFlow(input)
            | Filter([](int x) {return x > 0;})
            | AsVector();
    ASSERT_THAT(result, testing::ElementsAre(1, 123, 1015, 100, 1));
}

TEST(FilterTest, FilterNegativeNumbers) {
    std::vector<int> input = {-2, -3, 1, 123, -123, 1015, 100, -1, 0, 1};
    auto result = 
        AsDataFlow(input)
            | Filter([](int x) {return x < 0;})
            | AsVector();
    ASSERT_THAT(result, testing::ElementsAre(-2, -3, -123, -1));
}

TEST(FilterTest, FilterLetters) {
    std::string input = "abacaba";
    auto result = 
        AsDataFlow(input)
            | Filter([](char x) {return x != 'a';})
            | AsVector();
    ASSERT_THAT(result, testing::ElementsAre('b', 'c', 'b'));
}

TEST(FilterTest, FilterWebsites) {
    std::vector<Website> input = {
        Website("codeforces", "com"),
        Website("codeforces", "ru"),
        Website("github", "com"),
        Website("telegram", "org"),
        Website("vk", "ru"),
        Website("youtube", "com")
    };
    std::stringstream output;
    AsDataFlow(input)
        | Filter([](const Website& site) {return site.extension == "ru";})
        | Write(output, ' ');
    ASSERT_EQ(output.str(), "codeforces.ru vk.ru ");
}
