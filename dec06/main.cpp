
#include <cassert>

import aoc;

using light_id = int;
using connections_map = aoc::hash_map<light_id, std::vector<light_id>>;

auto parse_input = [](std::string_view input) -> connections_map {
    connections_map map;

    flux::split_string(input, '\n')
        .filter([](std::string_view line) { return !line.empty(); })
        .for_each([&](std::string_view line) {
            auto dash = line.find('-');
            int a = aoc::parse<int>(line.substr(0, dash));

            flux::split_string(line.substr(dash + 1), ',')
                .map(aoc::parse<int>)
                .for_each([&](int b) {
                    map[a].push_back(b);
                    map[b].push_back(a);
                });
        });

    return map;
};

auto find_nodes_at_distance
    = [](connections_map const& connections, light_id from,
         int dist) -> std::vector<light_id> {
    aoc::hash_map<light_id, int> dists;
    dists[from] = 0;
    std::queue<light_id> queue;
    queue.push(from);

    while (!queue.empty()) {
        auto node = queue.front();
        queue.pop();

        auto next_dist = 1 + dists.at(node);

        if (next_dist > dist) {
            continue;
        }

        for (light_id next_node : connections.at(node)) {
            auto iter = dists.find(next_node);
            if (iter == dists.end() || next_dist < iter->second) {
                dists[next_node] = next_dist;
                queue.push(next_node);
            }
        }
    }

    return flux::ref(dists)
        .filter([dist](auto const& pair) { return pair.second == dist; })
        .map([](auto const& pair) { return pair.first; })
        .to<std::vector>();
};

// Algorithm:
// * Find the corner nodes, i.e. those with exactly two connections
// * For each corner, list the nodes that are exactly the "middle" distance away
//   (these are on the diagonal connecting the two adjacent corners)
// * The intersection of these node lists should have size 1, i.e. the middle
// node
auto part1 = [](connections_map const& connections) -> light_id {
    int dist_to_middle = int(std::sqrt(connections.size())) - 1;

    return flux::ref(connections)
        .filter([](auto const& pair) { return pair.second.size() == 2; })
        .map([&](auto const& pair) {
            auto nodes = find_nodes_at_distance(connections, pair.first,
                                                dist_to_middle);
            flux::sort(nodes);
            return nodes;
        })
        .take(3)
        .fold_first([](auto accum, auto vec) {
            return flux::set_intersection(std::move(accum), std::move(vec))
                .template to<std::vector>();
        })
        .value()
        .at(0);
};

using pos_t = aoc::vec2_t<int>;
using positions_map = aoc::hash_map<light_id, pos_t>;

auto find_distance = [](connections_map const& connections, light_id from,
                        light_id to) -> int {
    using queue_t
        = std::priority_queue<std::pair<int, light_id>,
                              std::vector<std::pair<int, light_id>>,
                              decltype([](std::pair<int, light_id> const& lhs,
                                          std::pair<int, light_id> const& rhs) {
                                  return rhs.first < lhs.first;
                              })>;
    queue_t queue;
    aoc::hash_map<light_id, int> dists;

    queue.push({0, from});

    while (!queue.empty()) {
        auto [current_dist, current] = queue.top();
        queue.pop();

        if (current == to) {
            break;
        }

        int next_dist = 1 + current_dist;

        for (light_id next : connections.at(current)) {
            auto iter = dists.find(next);
            if (iter == dists.cend() || next_dist < iter->second) {
                dists[next] = next_dist;
                queue.push({next_dist, next});
            }
        }
    }

    return dists.at(to);
};

auto all_pos_of_dist_n = [](pos_t p, int n) -> std::vector<pos_t> {
    return flux::ints(-n, n + 1)
        .map([&](int x) {
            return flux::ints(-n, n + 1)
                .filter([=](int y) { return aoc::abs(x) + aoc::abs(y) == n; })
                .map([=](int y) { return p + pos_t{x, y}; });
        })
        .flatten()
        .to<std::vector>();
};

using fixed_nodes_t = std::array<std::pair<light_id, pos_t>, 3>;

// Algorithm:
// * For each given node (1, 2, 3), calculate the distance to the target node (7
//   or 2026)
// * Generate a list of all points which are the target distance away from the
//   given position of each node
// * Take the intersection of those lists, which is hopefully exactly one point
auto part2 = [](connections_map const& connections, fixed_nodes_t fixed,
                light_id target) -> pos_t {
    return flux::ref(fixed)
        .map(flux::unpack([&](light_id id, pos_t pos) {
            int dist = find_distance(connections, id, target);
            std::vector points = all_pos_of_dist_n(pos, dist);
            flux::sort(points);
            return points;
        }))
        .fold_first([](auto accum, auto vec) {
            return flux::set_intersection(std::move(accum), std::move(vec))
                .template to<std::vector>();
        })
        .value()
        .at(0);

    return {0, 0};
};

constexpr auto& test_data =
    R"(7-8
6-9,8
1-4,6
5-7,6,2
9-2,4
3-1
8-3
)";

int main(int argc, char** argv)
{
    {
        auto test_connections = parse_input(test_data);
        assert(part1(test_connections) == 6);

        constexpr fixed_nodes_t fixed_points{
            std::pair{1, pos_t{11, 20}}, {2, {10, 22}}, {3, {12, 20}}};

        assert(part2(test_connections, fixed_points, 7) == pos_t(12, 22));
    }

    if (argc < 2) {
        std::println(std::cerr, "No input");
        return -1;
    }

    auto connections = parse_input(aoc::string_from_file(argv[1]));

    std::println("Part 1: {}", part1(connections));

    constexpr fixed_nodes_t fixed_points{
        std::pair{1, pos_t{47, 30}}, {2, {29, 59}}, {3, {56, 35}}};
    auto p2 = part2(connections, fixed_points, 2026);
    std::println("Part 2: {},{}", p2.x, p2.y);
}