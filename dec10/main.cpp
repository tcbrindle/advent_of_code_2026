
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

template <typename G>
concept Graph
    = std::regular<typename G::node_type> && std::regular<typename G::cost_type>
    && requires(G const& graph, G::node_type const& n) {
           {
               graph.get_neighbours(n)
           } -> std::ranges::input_range; // of G::node_type
           { graph.at_goal(n) } -> std::same_as<bool>;
           { graph.get_cost(n, n) } -> std::same_as<typename G::cost_type>;
           {
               graph.estimated_cost_to_goal(n)
           } -> std::same_as<typename G::cost_type>;
       };

template <Graph G>
struct a_star_result {
    typename G::node_type end_node;
    typename G::cost_type end_cost;
};

template <Graph G>
auto a_star(G const& graph, typename G::node_type start) -> a_star_result<G>
{
    using node_t = typename G::node_type;
    using cost_t = typename G::cost_type;

    auto queue_cmp = [](std::pair<cost_t, node_t> const& lhs,
                        std::pair<cost_t, node_t> const& rhs) {
        return lhs.first > rhs.first;
    };

    using queue_t = std::priority_queue<std::pair<cost_t, node_t>,
                                        std::vector<std::pair<cost_t, node_t>>,
                                        decltype(queue_cmp)>;
    using cost_map_t = aoc::hash_map<node_t, cost_t>;

    queue_t queue(queue_cmp);
    cost_map_t cost_map;

    queue.push({0, start});
    cost_map[start] = 0;

    while (!queue.empty()) {
        node_t current = queue.top().second;
        queue.pop();

        cost_t current_cost = cost_map.at(current);

        if (graph.at_goal(current)) {
            return {std::move(current), std::move(current_cost)};
        }

        for (node_t const& next : graph.get_neighbours(current)) {
            cost_t next_cost = current_cost + graph.get_cost(current, next);
            if (auto iter = cost_map.find(next);
                iter == cost_map.cend() || next_cost < iter->second) {
                cost_map[next] = next_cost;
                cost_t next_priority
                    = next_cost + graph.estimated_cost_to_goal(next);
                queue.push({next_priority, next});
            }
        }
    }

    throw std::runtime_error("A*: could not find path to goal");
};

struct graph_p1 {
    grid_t const& grid;

    using node_type = pos_t;
    using cost_type = int;

    constexpr auto get_neighbours(this graph_p1 const& self,
                                  node_type const& pos)
    {
        return flux::ref(directions)
            .map([pos](pos_t const& dir) { return pos + dir; })
            .filter([&](pos_t const& pos) { return self.grid[pos] != '#'; });
    }

    static constexpr auto get_cost(node_type const&, node_type const&)
        -> cost_type
    {
        return 1;
    }

    constexpr auto at_goal(this graph_p1 const& self, node_type const& pos)
        -> bool
    {
        return self.grid[pos] == 'S';
    }

    static constexpr auto estimated_cost_to_goal(node_type const&) -> cost_type
    {
        return 0;
    }
};
static_assert(Graph<graph_p1>);

auto process_grid_p1 = [](grid_t const& grid) -> i64 {
    return grid.positions()
        .filter([&grid](pos_t pos) { return grid[pos] == '@'; })
        .map([&grid](pos_t pos) -> i64 {
            return a_star(graph_p1(grid), pos).end_cost;
        })
        .sum();
};

auto part1(std::vector<grid_t> const& grids) -> i64
{
    return flux::ref(grids).map(process_grid_p1).product();
}

// Breadth-first search that returns the position of the
// nearest/only 'S' reachable from `start`
auto gimme_shelter(grid_t const& grid, pos_t start) -> pos_t
{
    std::queue<pos_t> queue;
    queue.push(start);
    aoc::hash_set<pos_t> visited;

    while (!queue.empty()) {
        auto pos = queue.front();
        queue.pop();

        for (auto dir : directions) {
            pos_t next = pos + dir;
            if (grid[next] == 'S') {
                return next;
            } else if (grid[next] != '#') {
                if (!visited.contains(next)) {
                    visited.insert(pos);
                    queue.push(next);
                }
            }
        }
    }
    throw std::runtime_error("Could not find goal!");
};

struct graph_p2 {
    using node_type = std::vector<pos_t>;
    using cost_type = int;

    constexpr auto get_neighbours(this graph_p2 const& self,
                                  node_type const& loc)
    {
        return flux::ref(directions)
            .map([&](pos_t const& dir) -> node_type {
                return flux::ref(loc)
                    .map([&](pos_t const& p) {
                        return self.grid[p + dir] == '#' ? p : p + dir;
                    })
                    .to<node_type>();
            })
            .filter([&](node_type const& next) { return next != loc; });
    }

    static constexpr auto get_cost(node_type const&, node_type const&)
        -> cost_type
    {
        return 1;
    }

    constexpr auto at_goal(this graph_p2 const& self, node_type const& loc)
        -> bool
    {
        return loc == self.goal;
    }

    constexpr auto estimated_cost_to_goal(this graph_p2 const& self,
                                          node_type const& loc) -> cost_type
    {
        auto dist = [](pos_t const& a, pos_t const& b) {
            return aoc::abs(a.x - b.x) + aoc::abs(a.y - b.y);
        };
        return flux::zip_map(dist, flux::ref(loc), flux::ref(self.goal))
            .max()
            .value();
    }

    grid_t const& grid;
    node_type const& goal;
};
static_assert(Graph<graph_p2>);

auto process_grid_p2 = [](grid_t const& grid) -> i64 {
    auto start = grid.positions()
                     .filter([&grid](pos_t pos) { return grid[pos] == '@'; })
                     .to<std::vector>();

    auto const shelters
        = flux::ref(start)
              .map([&](auto pos) { return gimme_shelter(grid, pos); })
              .to<std::vector>();

    return a_star(graph_p2(grid, shelters), start).end_cost;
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
    std::println("Part 2: {}", part2(grids));
}