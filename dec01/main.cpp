
#include <cassert>

import aoc;

using usize = std::size_t;
using frequency_table_t = std::vector<std::pair<usize, usize>>;

constexpr auto parse_input = [](std::string_view input) -> frequency_table_t {
    std::array<usize, 1000> freqs{};

    flux::split_string(input, '\n')
        .filter([](auto line) { return !line.empty(); })
        .map(aoc::parse<usize>)
        .for_each([&](auto i) { ++freqs.at(i); });

    return flux::zip(flux::iota(0uz, freqs.size()), flux::ref(freqs))
        .filter([](auto pair) { return pair.second != 0; })
        .to<frequency_table_t>();
};

constexpr auto solve = [](frequency_table_t freqs) -> std::pair<usize, usize> {
    flux::sort(freqs, [](auto const& p1, auto const& p2) { return p2.second <=> p1.second; });

    auto keys = &frequency_table_t::value_type::first;
    auto p1 = flux::ref(freqs).map(keys).take(3).product();
    auto p2 = flux::ref(freqs).map(keys).drop(freqs.size() - 3).product();

    return {p1, p2};
};

constexpr auto test_data = R"(
57
57
55
57
76
78
57
45
43
78
43
76
43
78
57
45
57
76
43
43
76
)";

static_assert([] {
    auto [p1, p2] = solve(parse_input(test_data));
    return p1 == 186276 && p2 == 193050;
}());

int main(int argc, char** argv)
{
    if (argc < 2) {
        std::println(std::cerr, "No input");
        return -1;
    }

    auto input = parse_input(aoc::string_from_file(argv[1]));
    auto [p1, p2] = solve(std::move(input));
    std::println("Part 1: {}", p1);
    std::println("Part 2: {}", p2);
}