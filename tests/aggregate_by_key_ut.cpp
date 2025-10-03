#include <processing.h>

#include <format>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

struct Employee {
    uint64_t department_id;
    std::string name;

    bool operator==(const Employee& other) const = default;
};

TEST(AggregateByKeyTest, CountingAggregatedValues) {
    std::vector<std::string> input = {"name4", "name0", "name1", "name0", "name2", "name0", "name1"};

    auto result =
        AsDataFlow(input)
            | AggregateByKey(
                std::size_t{0},
                [](const std::string&, std::size_t& accumulated) { ++accumulated; },
                [](const std::string& token) { return token; }
            )
            | AsVector();

    ASSERT_THAT(
        result,
        ::testing::ElementsAre(
            std::make_pair("name4", 1),
            std::make_pair("name0", 3),
            std::make_pair("name1", 2),
            std::make_pair("name2", 1)
        )
    );
}

TEST(AggregateByKeyTest, AggregatingWithSeveralOutputsForEachKey) {
    std::vector<Employee> employees = {
        {3, "name1"},
        {1, "name1"},
        {1, "name2"},
        {2, "name1"},
        {2, "name2"},
        {2, "name3"}
    };

    auto result =
        AsDataFlow(employees)
            | AggregateByKey(
                std::vector<Employee>{},
                [](const Employee& employee, std::vector<Employee>& accumulated) {
                    if (accumulated.size() == 2) {
                        return;
                    }
                    accumulated.push_back(employee);
                },
                [](const Employee& employee) { return employee.department_id; }
            )
            | AsVector();

    ASSERT_THAT(
        result,
        ::testing::ElementsAre(
            std::make_pair(3, std::vector<Employee>{Employee{3, "name1"}}),
            std::make_pair(1, std::vector<Employee>{Employee{1, "name1"}, Employee{1, "name2"}}),
            std::make_pair(2, std::vector<Employee>{Employee{2, "name1"}, Employee{2, "name2"}})
        )
    );
}

TEST(AggregateByKeyTest, AggregateAndSplitAndTransform) {
    std::vector<std::stringstream> input(2);
    input[0] << "1 2 1 2 3 3";
    input[1] << "3 3 3 1 1 1";
    std::stringstream output;

    AsDataFlow(input)
        | Split(" ")
        | AggregateByKey(
            0uz,
            [](const std::string&, std::size_t& count) {++count;},
            [](const std::string& token) {return token;}
        )
        | Transform([](const std::pair<std::string, std::size_t>& pair) {return std::format("{} - {}", pair.first, pair.second);})
        | Out(output);
    ASSERT_EQ(output.str(), "1 - 5 2 - 2 3 - 5 ");
}

TEST(AggregateByKeyTest, CountLetters) {
    std::string input = "Less";
    auto result = 
        AsDataFlow(input) 
        | AggregateByKey(
            0uz,
            [](char, std::size_t& count) {++count;},
            [](char token) {return token;}
        ) | AsVector();
    ASSERT_THAT(result, 
                ::testing::ElementsAreArray(
                    std::vector<std::pair<char, std::size_t>>{{'L', 1}, {'e', 1}, {'s', 2}})
                );
}
