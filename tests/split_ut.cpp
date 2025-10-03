#include <processing.h>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

TEST(ReadTest, ByNewLine) {
    std::vector<std::stringstream> files(2);
    files[0] << "1\n2\n3\n4\n5";
    files[1] << "6\n7\n8\n9\n10";
    auto result = AsDataFlow(files) | Split("\n") | AsVector();
    ASSERT_THAT(result, testing::ElementsAre("1", "2", "3", "4", "5", "6", "7", "8", "9", "10"));
}

TEST(ReadTest, BySpace) {
    std::vector<std::stringstream> files(2);
    files[0] << "1 2 3 4 5";
    files[1] << "6 7 8 9 10";
    auto result = AsDataFlow(files) | Split(" ") | AsVector();
    ASSERT_THAT(result, testing::ElementsAre("1", "2", "3", "4", "5", "6", "7", "8", "9", "10"));
}

TEST(ReadTest, ExtraDelimiters) {
    std::vector<std::stringstream> files(1);
    files[0] << " 1\n1 \n";
    auto result = AsDataFlow(files) | Split(" \n") | AsVector();
    ASSERT_THAT(result, testing::ElementsAre("", "1", "1", "", ""));
}

TEST(ReadTest, ByMultipleSpaces) {
    std::vector<std::stringstream> files(1);
    files[0] << "1 2  3 ";
    std::stringstream output;
    auto result = AsDataFlow(files) | Split(" ") | AsVector() | Write(output, '|');
    ASSERT_EQ(output.str(), "1|2||3||");
}

TEST(ReadTest, OneElement) {
    std::vector<std::stringstream> files(1);
    files[0] << "123456";
    auto result = AsDataFlow(files) | Split(" abcdef") | AsVector();
    ASSERT_THAT(result, testing::ElementsAre("123456"));
}

TEST(ReadTest, ByMixedDelimiters) {
    std::vector<std::stringstream> files(2);
    files[0] << "1 2\t3\n4_5";
    files[1] << "6";
    auto result = AsDataFlow(files) | Split(" \t\n_-+") | AsVector();
    ASSERT_THAT(result, testing::ElementsAre("1", "2", "3", "4", "5", "6"));
}

TEST(ReadTest, Many) {
    std::vector<std::stringstream> files(2);
    files[0] << "1 2 3 4 5";
    files[1] << "6 7 8 9 10";
    auto result = AsDataFlow(files) | Split(" ") | AsVector();
}

TEST(ReadTest, OnlyDelimiters) {
    std::vector<std::stringstream> files(1);
    files[0] << "\n \t \n \t";
    auto result = AsDataFlow(files) | Split(" \n\t") | AsVector();
    ASSERT_THAT(result, testing::ElementsAre("", "", "", "", "", "", "", ""));
}

TEST(NonEmptySplit, ByNewLine) {
    std::vector<std::stringstream> files(2);
    files[0] << "1\n2\n3\n4\n5";
    files[1] << "6\n7\n8\n9\n10";
    auto result = AsDataFlow(files) | NonEmptySplit("\n") | AsVector();
    ASSERT_THAT(result, testing::ElementsAre("1", "2", "3", "4", "5", "6", "7", "8", "9", "10"));
}

TEST(NonEmptySplit, BySpace) {
    std::vector<std::stringstream> files(2);
    files[0] << "1 2 3 4 5";
    files[1] << "6 7 8 9 10";
    auto result = AsDataFlow(files) | NonEmptySplit(" ") | AsVector();
    ASSERT_THAT(result, testing::ElementsAre("1", "2", "3", "4", "5", "6", "7", "8", "9", "10"));
}

TEST(NonEmptySplit, ExtraDelimiters) {
    std::vector<std::stringstream> files(1);
    files[0] << " 1\n1 \n";
    auto result = AsDataFlow(files) | NonEmptySplit(" \n") | AsVector();
    ASSERT_THAT(result, testing::ElementsAre("1", "1"));
}

TEST(NonEmptySplit, ByMultipleSpaces) {
    std::vector<std::stringstream> files(1);
    files[0] << "1 2  3 ";
    std::stringstream output;
    auto result = AsDataFlow(files) | NonEmptySplit(" ") | AsVector() | Write(output, '|');
    ASSERT_EQ(output.str(), "1|2|3|");
}

TEST(NonEmptySplit, OneElement) {
    std::vector<std::stringstream> files(1);
    files[0] << "123456";
    auto result = AsDataFlow(files) | NonEmptySplit(" abcdef") | AsVector();
    ASSERT_THAT(result, testing::ElementsAre("123456"));
}

TEST(NonEmptySplit, ByMixedDelimiters) {
    std::vector<std::stringstream> files(2);
    files[0] << "1 2\t3\n4_5";
    files[1] << "6";
    auto result = AsDataFlow(files) | NonEmptySplit(" \t\n_-+") | AsVector();
    ASSERT_THAT(result, testing::ElementsAre("1", "2", "3", "4", "5", "6"));
}

TEST(NonEmptySplit, Many) {
    std::vector<std::stringstream> files(2);
    files[0] << "1 2 3 4 5";
    files[1] << "6 7 8 9 10";
    auto result = AsDataFlow(files) | NonEmptySplit(" ") | AsVector();
}

TEST(NonEmptySplit, OnlyDelimiters) {
    std::vector<std::stringstream> files(1);
    files[0] << "\n \t \n \t";
    auto result = AsDataFlow(files) | NonEmptySplit(" \n\t") | AsVector();
    ASSERT_THAT(result, testing::ElementsAre());
}
