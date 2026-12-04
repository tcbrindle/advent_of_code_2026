
import aoc;

auto compare_chunks = [](auto chunk1, auto chunk2) -> bool {
    return flux::zip(chunk1, chunk2).all(flux::unpack([](char a, char b) {
        return a == '?' || b == '?' || a == b;
    }));
};

// Compares every chunk against every other chunk, and returns true if
// they're all "equal" (ignoring ?s) -- kinda like Pythons `combinations(2)`
// (which Flux doesn't have right now, but should).
// This is definitely not the most efficient way to solve this problem,
// but never mind.
auto all_equal = [](flux::multipass_sequence auto chunks) -> bool {
    return flux::cursors(chunks).all([&](auto cur) {
        auto chunk1 = chunks[cur];
        return flux::slice(chunks, chunks.next(cur), flux::last)
            .all([&](auto chunk2) { return compare_chunks(chunk1, chunk2); });
    });
};

auto min_instructions = [](std::string_view str) -> int {
    return flux::ints(1, str.size())
        .filter([str](int sz) {
            return flux::chunk(str, sz)._(all_equal);
        })
        .front()
        .value_or(str.size());
};

auto part1 = [](std::string_view input) -> int {
    return flux::split_string(input, '\n')
        .filter([](std::string_view line) { return !line.empty(); })
        .map(min_instructions)
        .sum();
};

auto part2 = [](std::string_view input) -> int {
    auto str = flux::filter(input, flux::pred::neq('\n')).to<std::string>();
    return min_instructions(str);
};

static_assert(part1("rgbrgbrgbr") == 3);
static_assert(part1("?rv") == 2);
static_assert(part1("o??v???y") == 5);
static_assert(part1("??bg?v??") == 4);
static_assert(part1("??b?????") == 1);
static_assert(part1("???") == 1);

constexpr auto& test_data = R"(rro??
?g
?g???
??r?????
??g?
??
yy?v?o
???v
b?g??
?y??v?or
????r?o
??
?????
?r??v?r
)";
static_assert(part2(test_data) == 16);

int main(int argc, char** argv)
{
    if (argc < 2) {
        std::println(std::cerr, "No input");
        return -1;
    }

    auto const input = aoc::string_from_file(argv[1]);

    std::println("Part 1: {}", part1(input));
    std::println("Part 2: {}", part2(input));
}