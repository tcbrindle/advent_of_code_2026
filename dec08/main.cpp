
#include <cassert>

import aoc;

using usize = std::size_t;

auto parse_input
    = [](std::string_view input) -> std::tuple<std::string, usize, usize> {
    auto words = flux::split(input, flux::pred::in(' ', '\n'))
                     .to<std::vector<std::string>>();
    return {words.at(1), aoc::parse<usize>(words.at(4)),
            aoc::parse<usize>(words.at(7))};
};

auto get_step = [](usize seed_sz, usize pos) -> usize {
    return static_cast<usize>(
        1 + (std::floor(std::sqrt(1 + 8 * (pos - seed_sz - 1))) - 1) / 2);
};

auto find_char_at = [](std::string_view seed, usize pos) -> char {
    while (pos > seed.size()) {
        usize step = get_step(seed.size(), pos);
        usize lower = ((step * (step - 1)) / 2) + seed.size();
        pos = step + step + lower - pos;
    }
    return seed.at(pos - 1);
};

auto part1 = [](std::string_view seed, usize start, usize len) -> std::string {
    return flux::iota(start, start + len)
        .map([&](usize pos) { return find_char_at(seed, pos); })
        .to<std::string>();
};

auto part2 = [](std::string_view seed, usize start, usize len) -> std::string {
    return part1(seed, start + 100000000000000, len);
};

constexpr auto& test_input = R"(Seed: abcde
Password start: 60
Password length: 8
)";

// Alas, no constexpr std::sqrt before C++26 :(
#if 0
static_assert([] {
    auto [seed, start, len] = parse_input(test_input);
    return part1(seed, start, len) == "dceacbed";
}());

static_assert([] {
    auto [seed, start, len] = parse_input(test_input);
    return part2(seed, start, len) == "edebcaac";
});
#endif

int main(int argc, char** argv)
{
    // Tests
    {
        [[maybe_unused]] auto [seed, start, len] = parse_input(test_input);

        assert(part1(seed, start, len) == "dceacbed");
        assert(part2(seed, start, len) == "edebcaac");
    }

    if (argc < 2) {
        std::println(std::cerr, "No input");
        return -1;
    }

    auto [seed, start, len] = parse_input(aoc::string_from_file(argv[1]));

    std::println("Part 1: {}", part1(seed, start, len));
    std::println("Part 2: {}", part2(seed, start, len));
}