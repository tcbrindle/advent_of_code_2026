
import aoc;

auto colour_to_int = [](char c) {
    switch (c) {
    case 'r': return 6;
    case 'o': return 1;
    case 'y': return 2;
    case 'g': return 3;
    case 'b': return 4;
    case 'v': return 5;
    default: __builtin_trap();
    }
};

auto distance = [](char from, char to) {
    int d = colour_to_int(to) - colour_to_int(from);
    return d > 0 ? d : d + 6;
};

auto part1 = [](std::string_view prog) -> int {
    return distance('r', prog[0]) + flux::pairwise_map(prog, distance).sum();
};

auto part2 = [](std::string prog) -> int {
    flux::sort(prog, flux::proj(flux::cmp::reverse_compare, colour_to_int));
    return part1(prog);
};

static_assert(part1("obbvb") == 16);
static_assert(part1("roygbv") == 11);
static_assert(part1("vbgyor") == 30);
static_assert(part1("vvvvvv") == 35);

static_assert(part2("rybryb") == 32);
static_assert(part2("vrvbvg") == 33);
static_assert(part2("groovyyoyo") == 55);
static_assert(part2("roygbvroygbvroygbv") == 103);

int main(int argc, char** argv)
{
    if (argc < 2) {
        std::println(std::cerr, "No input");
        return -1;
    }

    auto program = aoc::string_from_file(argv[1]);

    // My downloaded input file has an extra newline character at the end,
    // so chop it off
    program.pop_back();

    std::println("Part 1: {}", part1(program));
    std::println("Part 2: {}", part2(program));
}