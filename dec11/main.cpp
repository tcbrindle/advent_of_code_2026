
import aoc;

using i64 = std::int64_t;
using usize = std::size_t;

enum class instruction_kind { add, subtract_from };
enum class condition { none, less_than, greater_than };

struct instruction {
    instruction_kind kind;
    i64 value;
    condition cond = condition::none;
    i64 compare = 0;
};

auto parse_input = [](std::string_view input) -> std::vector<instruction> {
    return flux::split_string(input, '\n')
        .filter([](std::string_view line) { return !line.empty(); })
        .map([](std::string_view line) -> instruction {
            auto words = flux::split_string(line, ' ').to<std::vector>();

            instruction inst{};

            if (auto opt = aoc::try_parse<i64>(words.at(2))) {
                inst.kind = instruction_kind::subtract_from;
                inst.value = *opt;
            } else {
                inst.kind = instruction_kind::add;
                inst.value = aoc::parse<i64>(words.at(4));
            }

            if (words.size() > 5) {
                inst.compare = aoc::parse<i64>(words.at(8));
                if (words.at(7) == "<") {
                    inst.cond = condition::less_than;
                } else if (words.at(7) == ">") {
                    inst.cond = condition::greater_than;
                }
            }

            return inst;
        })
        .to<std::vector>();
};

auto apply_instruction_p1 = [](i64 acc, instruction const& inst) -> i64 {
    if (inst.cond == condition::less_than && (acc >= inst.compare)) {
        return acc;
    } else if (inst.cond == condition::greater_than && (acc <= inst.compare)) {
        return acc;
    }

    if (inst.kind == instruction_kind::subtract_from) {
        return inst.value - acc;
    } else {
        return acc + inst.value;
    }
};

auto part1 = [](std::vector<instruction> const& instructions) -> i64 {
    return flux::ref(instructions).fold(apply_instruction_p1, 2026);
};

struct range {
    i64 lo;
    i64 hi;

    auto operator<=>(this range const&, range const&) = default;
};

auto merge_ranges = [](std::vector<range> in) -> std::vector<range> {
    std::ranges::sort(in);

    // Can I find a nice Flux-y way of doing this?
    std::vector<range> out;
    out.reserve(in.size());

    auto iter = in.cbegin();
    auto const end = in.cend();

    while (iter != end) {
        range merged = *iter;

        auto next = std::next(iter);
        while (next != end) {
            if ((merged.hi - next->lo) >= -1) {
                merged.hi = next->hi;
                ++next;
            } else {
                break;
            }
        }

        iter = next;
        out.push_back(merged);
    }

    return out;
};

auto process_instruction_p2
    = [](std::vector<range> ranges,
         instruction const& inst) -> std::vector<range> {
    std::vector<range> next;

    for (auto [p_lo, p_hi] : ranges) {
        i64 n_lo = p_lo - inst.value;
        i64 n_hi = p_hi - inst.value;

        if (inst.kind == instruction_kind::subtract_from) {
            n_lo = -n_lo;
            n_hi = -n_hi;
            std::swap(n_hi, n_lo);
        }

        if (inst.cond == condition::none) {
            next.push_back({n_lo, n_hi});
        } else if (inst.cond == condition::less_than) {
            if (n_lo < inst.compare) {
                next.push_back({n_lo, std::min(inst.compare - 1, n_hi)});
            }
            if (p_hi >= inst.compare) {
                next.push_back({std::max(p_lo, inst.compare), p_hi});
            }
        } else if (inst.cond == condition::greater_than) {
            if (n_hi > inst.compare) {
                next.push_back({std::max(inst.compare + 1, n_lo), n_hi});
            }
            if (p_lo <= inst.compare) {
                next.push_back({p_lo, std::min(inst.compare, p_hi)});
            }
        }
    }

    return merge_ranges(std::move(next));
};

auto part2 = [](std::vector<instruction> const& instructions) -> i64 {
    auto ranges
        = flux::ref(instructions)
              .reverse()
              .fold(process_instruction_p2, std::vector<range>{{2026, 2026}});

    return flux::ref(ranges)
        .map([](range const& r) { return 1 + r.hi - r.lo; })
        .sum();
};

constexpr auto& test_data =
    R"(acc = acc + 48 if acc < 460
acc = 1538 - acc
acc = 2109 - acc if acc > 1055
acc = acc + 513
acc = acc + -8 if acc > 1554
acc = 3937 - acc
acc = 4773 - acc if acc > 2385
acc = acc + 1 if acc > 2380
acc = 4765 - acc if acc < 2382
acc = acc + -1 if acc < 2384
acc = 4769 - acc if acc < 2385
acc = acc + -359
)";
static_assert(part1(parse_input(test_data)) == 3545);
static_assert(part2(parse_input(test_data)) == 40);

int main(int argc, char** argv)
{
    if (argc < 2) {
        std::println(std::cerr, "No input");
        return -1;
    }

    auto input = parse_input(aoc::string_from_file(argv[1]));
    std::println("Part 1: {}", part1(input));
    std::println("Part 2: {}", part2(input));
}