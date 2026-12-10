
#include <cassert>

import aoc;

using i64 = std::int64_t;
using usize = std::size_t;
using pos_t = aoc::vec2_t<int>;

constexpr auto directions
    = std::array<pos_t, 4>{pos_t{0, -1}, {1, 0}, {0, 1}, {-1, 0}};

// C++ nonsense so we can use a vector of positions as a hash table key
template <typename T>
struct ankerl::unordered_dense::hash<std::vector<aoc::vec2_t<T>>> {
    using is_avalanching = void;

    [[nodiscard]] auto
    operator()(std::vector<aoc::vec2_t<T>> const& vec) const noexcept
        -> std::uint64_t
    {
        auto hasher = ankerl::unordered_dense::hash<aoc::vec2_t<T>>{};
        std::uint64_t h1 = vec.size();

        for (auto const& pos : vec) {
            std::uint64_t h2 = hasher(pos);
            // Taken from boost::hash_combine
            h1 ^= h2 + 0x9e3779b9 + (h1 << 6) + (h1 >> 2);
        }
        return h1;
    }
};

struct grid_t {
    static constexpr auto from_string(std::string_view str) -> grid_t
    {
        return grid_t{
            .data = flux::filter(str, flux::pred::neq('\n')).to<std::string>(),
            .width = (int)str.find('\n')};
    }

    constexpr auto operator[](this grid_t const& self, pos_t const& pos) -> char
    {
        if (pos.x < 0 || pos.x >= self.width || pos.y < 0
            || pos.y >= self.height) {
            return '#';
        } else {
            return self.data.at(usize(pos.y * self.width + pos.x));
        }
    }

    constexpr auto positions(this grid_t const& self) -> flux::iterable auto
    {
        return flux::cartesian_product_map(
            [](int y, int x) { return pos_t{x, y}; },
            flux::iota(0, self.height), flux::iota(0, self.width));
    }

    std::string data;
    int width;
    int height = int(data.size()) / width;
};

auto parse_input(std::string_view input) -> std::vector<grid_t>
{
    return flux::split_string(input, "\n\n")
        .map(&grid_t::from_string)
        .to<std::vector>();
}

auto bfs_part1 = [](grid_t const& grid, pos_t const& start) -> int {
    std::queue<pos_t> queue;
    aoc::hash_map<pos_t, int> dists;

    queue.push(start);
    dists[start] = 0;

    while (!queue.empty()) {
        pos_t pos = queue.front();
        queue.pop();

        int dist = dists.at(pos);

        if (grid[pos] == 'S') {
            return dist;
        }

        for (pos_t dir : directions) {
            pos_t next = pos + dir;
            if (grid[next] == '#') {
                continue;
            }
            if (!dists.contains(next)) {
                queue.push(next);
                dists[next] = 1 + dist;
            }
        }
    }

    throw std::runtime_error("BFS: Could not reach goal");
};

auto part1(std::vector<grid_t> const& grids) -> i64
{
    return flux::ref(grids)
        .map([](grid_t const& grid) -> i64 {
            return grid.positions()
                .filter([&grid](pos_t pos) { return grid[pos] == '@'; })
                .map([&grid](pos_t pos) -> i64 { return bfs_part1(grid, pos); })
                .sum();
        })
        .product();
}

auto compute_shortest_distances = [](grid_t const& grid) {
    aoc::hash_map<pos_t, int> table;

    for (pos_t pos : grid.positions()) {
        if (grid[pos] != '#') {
            table[pos] = bfs_part1(grid, pos);
        }
    }

    return table;
};

auto get_neighbours_p2(grid_t const& grid, std::vector<pos_t> const& loc)
{
    return flux::ref(directions)
        .map([&](pos_t const& dir) {
            return flux::ref(loc)
                .map([&](pos_t const& p) {
                    return grid[p + dir] == '#' ? p : p + dir;
                })
                .to<std::vector>();
        })
        .filter([&](auto const& next) { return next != loc; });
}

auto a_star_part2(grid_t const& grid,
                  aoc::hash_map<pos_t, int> const& dist_table,
                  std::vector<pos_t> const& start) -> int
{
    using node_t = std::vector<pos_t>;

    struct state_t {
        int priority;
        int cost;
        node_t node;

        auto operator<=>(this state_t const& lhs, state_t const& rhs)
        {
            auto cmp = rhs.priority <=> lhs.priority;
            if (std::is_eq(cmp)) {
                return lhs.cost <=> rhs.cost;
            } else {
                return cmp;
            }
        }
    };

    using queue_t = std::priority_queue<state_t>;
    using dist_map_t = aoc::hash_map<node_t, int>;

    queue_t queue;
    dist_map_t dist_map;

    queue.push({0, 0, start});
    dist_map[start] = 0;

    while (!queue.empty()) {
        auto [_, current_dist, current_node] = queue.top();
        queue.pop();

        if (flux::all(current_node,
                      [&](pos_t const& p) { return grid[p] == 'S'; })) {
            return current_dist;
        }

        for (const node_t next : get_neighbours_p2(grid, current_node)) {
            int next_dist = current_dist + 1;
            if (auto iter = dist_map.find(next);
                iter == dist_map.cend() || next_dist < iter->second) {
                dist_map[next] = next_dist;
                int dist_to_goal
                    = flux::ref(next)
                          .map([&](pos_t const& p) { return dist_table.at(p); })
                          .max()
                          .value();
                queue.push({next_dist + dist_to_goal, next_dist, next});
            }
        }
    }

    throw std::runtime_error("A* could not find path to goal");
};

auto process_grid_p2 = [](grid_t const& grid) -> i64 {
    auto start = grid.positions()
                     .filter([&grid](pos_t pos) { return grid[pos] == '@'; })
                     .to<std::vector>();

    auto dist_table = compute_shortest_distances(grid);

    return a_star_part2(grid, dist_table, start);
};

auto part2(std::vector<grid_t> const& grids) -> i64
{
    return flux::ref(grids).map(process_grid_p2).product();
}

constexpr auto& test_data =
    R"(###################
#@#...#@....#@....#
#.#.#.#.###.#.#####
#...#.#.#.#.#.#...#
#.#####.#.#.#.#.#.#
#....S#...#S#...#S#
###################

#########################
#@..#.#@....#@..#.#@....#
#.###.#.#####.#.#.#####.#
#.....#.#...#.#.#.#.#...#
#####.#.#.###.###.#.#.###
#....S#....S#....S#....S#
#########################

#########################
#@..#...#@....#.#@......#
#.#.#.#.#.#####.#.#.#####
#.#...#.#.#.....#.#.....#
#.#######.#.###.#.#####.#
#...#...#.#...#.#.#...#.#
#.#.#.###.###.#.#.###.#.#
#.#....S#.....#S#...#..S#
#########################
)";

int main(int argc, char** argv)
{
    {
        [[maybe_unused]]
        auto test_grids = parse_input(test_data);

        assert(part1(test_grids) == 48384);
        assert(part2(test_grids) == 21 * 16 * 34);
    }

    if (argc < 2) {
        std::println(std::cerr, "No input");
        return -1;
    }

    auto grids = parse_input(aoc::string_from_file(argv[1]));

    std::println("Part 1: {}", part1(grids));
    auto [p2, t2] = aoc::timed(part2, grids);
    std::println("Part 2: {} ({})", p2, t2);
}