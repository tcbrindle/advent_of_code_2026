
#include <cassert>

import aoc;

auto to_int = [](std::string_view str) {
    int i;
    std::from_chars(str.data(), str.data() + str.size(), i);
    return i;
};

auto to_string = [](int i) -> std::string {
    char buf[8];
    auto [ptr, ec] = std::to_chars(buf, buf + sizeof(buf), i);
    return std::string(buf, ptr);
};

auto to_octal = [](int i) -> std::string {
    char buf[8];
    auto [ptr, ec] = std::to_chars(buf, buf + sizeof(buf), i, 8);
    return std::string(buf, ptr);
};

enum class button_type { append, multiply, divide, replace, octal, backspace };

struct button {
    button_type type;
    char arg1;
    char arg2;
};

auto parse_button = [](std::string_view str) -> button {
    using enum button_type;
    if (str == "[oct]") {
        return button{.type = octal};
    } else if (str == "[bksp]") {
        return button{.type = backspace};
    } else if (str.at(1) == '*') {
        return button{.type = multiply, .arg1 = str.at(2)};
    } else if (str.at(1) == '/') {
        return button{.type = divide, .arg1 = str.at(2)};
    } else if (str.at(2) == '-') {
        return button{.type = replace, .arg1 = str.at(1), .arg2 = str.at(4)};
    } else {
        return button{.type = append, .arg1 = str.at(1)};
    }
};

auto parse_input = [](std::string_view input) -> std::vector<button> {
    return flux::split_string(input, ' ')
        .filter([](auto str) { return !str.empty(); })
        .map(parse_button)
        .to<std::vector>();
};

auto apply = [](button const& btn, int val) -> int {
    using enum button_type;
    switch (btn.type) {
    case append:
        val *= 10;
        val += btn.arg1 - '0';
        break;
    case multiply: val *= btn.arg1 - '0'; break;
    case divide: val /= btn.arg1 - '0'; break;
    case replace: {
        auto str = to_string(val);
        std::ranges::replace(str, btn.arg1, btn.arg2);
        val = to_int(str);
        break;
    }
    case octal: val = to_int(to_octal(val)); break;
    case backspace: val /= 10; break;
    }
    return val;
};

auto part1 = [](std::vector<button> const& buttons) -> int {
    aoc::hash_set<int> values{0};

    for (int _ : flux::ints(0, 3)) {
        for (int val : auto{values}) {
            for (auto const& btn : buttons) {
                values.insert(apply(btn, val));
            }
        }
    }

    return flux::sum(values);
};

auto part2 = [](std::vector<button> const& buttons) -> int {
    aoc::hash_set<int> values{0};

    while (true) {
        auto prev_values = values;
        for (int val : prev_values) {
            for (auto const& btn : buttons) {
                auto new_val = apply(btn, val);
                if (new_val < 10000) {
                    values.insert(new_val);
                }
            }
        }
        if (values.size() == prev_values.size()) {
            break;
        }
    }

    return flux::sum(values);
};

constexpr auto& test_data = R"([9] [*9] [/2] [1->9] [oct] [bksp])";

int main(int argc, char** argv)
{
    {
        [[maybe_unused]] auto test_input = parse_input(test_data);
        assert(part1(test_input) == 4268);
        assert(part2(test_input) == 35332647);
    }

    if (argc < 2) {
        std::println(std::cerr, "No input");
        return -1;
    }

    auto input = parse_input(aoc::string_from_file(argv[1]));

    std::println("Part 1: {}", part1(input));
    std::println("Part 2: {}", part2(input));
}
