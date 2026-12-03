
import aoc;

using pos_t = aoc::vec2_t<int>;

struct grid_t {
    constexpr auto operator[](pos_t pos) const -> char
    {
        if (pos.x < 0 || pos.x >= size || pos.y < 0 || pos.y >= size) {
            return '.';
        } else {
            return data[pos.y * size + pos.x];
        }
    }

    constexpr auto positions() const
    {
        return flux::cartesian_power_map<2>(
            flux::iota(0, size), [](int x, int y) { return pos_t{x, y}; });
    }

    std::string data;
    int size;
};

auto parse_input = [](std::string_view input) -> grid_t {
    return grid_t{
        .data = flux::filter(input, flux::pred::in('#', '.')).to<std::string>(),
        .size = (int)input.find('\n')};
};

// Returns the corner offsets for a square of size `sz` and a "rotation" of
// `rot`, where rot is in [0, sz)
auto get_offsets = [](int sz, int rot) -> std::array<pos_t, 3> {
    return {pos_t{sz - rot, rot}, {-rot, sz - rot}, {sz - (2 * rot), sz}};
};

// Returns a sequence object which lazily generates the corner offsets
// for all possible squares for this grid size
template <bool AllowRotations>
auto get_all_offsets = [](int grid_sz) {
    if constexpr (AllowRotations) {
        return flux::ints(1, grid_sz)
            .map([](auto sq_sz) {
                return flux::ints(0, sq_sz).map(
                    [sq_sz](int rot) { return get_offsets(sq_sz, rot); });
            })
            .flatten();
    } else {
        return flux::ints(1, grid_sz).map([](auto sq_sz) {
            return get_offsets(sq_sz, 0);
        });
    }
};

template <bool AllowRotations>
auto solve = [](grid_t const& grid) -> int {
    auto corner_offsets = get_all_offsets<AllowRotations>(grid.size);

    return grid.positions()
        .filter([&](pos_t pos) { return grid[pos] == '#'; })
        .map([&](pos_t pos) -> int {
            return flux::count_if(corner_offsets, [&](auto offsets) {
                return flux::all(
                    offsets, [&](pos_t off) { return grid[pos + off] == '#'; });
            });
        })
        .sum();
};

constexpr auto part1 = solve<false>;
constexpr auto part2 = solve<true>;

/*
 * Part 1 test cases (lots and lots today)
 */

constexpr auto& test_data1 =
    R"(#...#
.....
.....
.....
#...#
)";
static_assert(part1(parse_input(test_data1)) == 1);

constexpr auto& test_data2 =
    R"(.#..#
.....
.....
.#..#
.....
)";
static_assert(part1(parse_input(test_data2)) == 1);

constexpr auto& test_data3 =
    R"(.....
.....
.##..
.##..
.....
)";
static_assert(part1(parse_input(test_data3)) == 1);

constexpr auto& test_data4 =
    R"(#.###
.##.#
##.##
.#.#.
.##.#
)";
static_assert(part1(parse_input(test_data4)) == 1);

constexpr auto& test_data5 =
    R"(#..#
.##.
.##.
#..#
)";
static_assert(part1(parse_input(test_data5)) == 2);

constexpr auto& test_data6 =
    R"(#...#
.....
..#.#
.....
#.#.#
)";
static_assert(part1(parse_input(test_data6)) == 2);

constexpr auto& test_data7 =
    R"(#...#..
.......
..#...#
.......
#...#..
.......
..#...#)";
static_assert(part1(parse_input(test_data7)) == 2);

constexpr auto& test_data8 =
    R"(.##..
.##.#
.....
#.##.
..##.
)";
static_assert(part1(parse_input(test_data8)) == 2);

constexpr auto& test_data9 =
    R"(#.#.#
.....
#.#.#
.....
#.#.#
)";
static_assert(part1(parse_input(test_data9)) == 5);

constexpr auto& test_data10 =
    R"(#####
#####
#####
#####
#####
)";
static_assert(part1(parse_input(test_data10)) == 30);

/*
 * Part 2 test cases
 */

constexpr auto& test_data11 =
    R"(#...#
.....
.....
.....
#...#
)";
static_assert(part2(parse_input(test_data11)) == 1);

constexpr auto& test_data12 =
    R"(.#...
....#
.....
#....
...#.
)";
static_assert(part2(parse_input(test_data12)) == 1);

constexpr auto& test_data13 =
    R"(..#..
.....
#...#
.....
..#..
)";
static_assert(part2(parse_input(test_data13)) == 1);

constexpr auto& test_data14 =
    R"(....#..
.......
#......
.......
......#
.......
..#....
)";
static_assert(part2(parse_input(test_data14)) == 1);

constexpr auto& test_data15 =
    R"(#..#..#
.......
.......
#..#..#
.......
.......
#..#..#)";
static_assert(part2(parse_input(test_data15)) == 6);

constexpr auto& test_data16 =
    R"(..#....
....#..
.#....#
...#...
#....#.
..#....
....#..
)";
static_assert(part2(parse_input(test_data16)) == 6);

constexpr auto& test_data17 =
    R"(#.###
.##.#
##.##
.#.#.
.##.#
)";
static_assert(part2(parse_input(test_data17)) == 5);

constexpr auto test_data18 =
    R"(#######
#######
#######
#######
#######
#######
#######
)";
static_assert(part2(parse_input(test_data18)) == 196);

int main(int argc, char** argv)
{
    if (argc < 2) {
        std::println(std::cerr, "No input");
        return -1;
    }

    auto const grid = parse_input(aoc::string_from_file(argv[1]));

    std::println("Part 1: {}", part1(grid));
    std::println("Part 2: {}", part2(grid));
}
