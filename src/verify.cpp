#include "burning_game.hpp"

#include <climits>
#include <cstdint>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace {

std::vector<std::pair<int, int>> path_edges(int n) {
    std::vector<std::pair<int, int>> e;
    for (int i = 0; i + 1 < n; ++i) {
        e.emplace_back(i, i + 1);
    }
    return e;
}

// K_{1,m}, center 0, leaves 1..m
std::vector<std::pair<int, int>> star_edges(int m) {
    std::vector<std::pair<int, int>> e;
    for (int i = 1; i <= m; ++i) {
        e.emplace_back(0, i);
    }
    return e;
}

int naive_value(const std::vector<uint32_t>& adj, uint32_t full,
                uint32_t mask, int turn) {
    uint32_t s = mask;
    for (uint32_t m = mask; m; m &= (m - 1u)) {
        s |= adj[__builtin_ctz(m)];
    }
    if (s == full) {
        return 1;
    }

    int best = (turn == 0) ? INT_MAX : -1;
    uint32_t un = full & ~s;
    while (un) {
        uint32_t b = un & (~un + 1u);
        uint32_t next = s | b;
        int val = (next == full) ? 1 : 1 + naive_value(adj, full, next, turn ^ 1);
        if (turn == 0) {
            if (val < best) best = val;
        } else {
            if (val > best) best = val;
        }
        un ^= b;
    }
    return best;
}

int failures = 0;

void check_case(const std::string& name, int n,
                const std::vector<std::pair<int, int>>& edges,
                int expected_bg, int expected_bgp) {
    BurningGame solver(n);
    solver.set_edges(edges);
    auto [bg, bgp] = solver.solve();
    if (bg == expected_bg && bgp == expected_bgp) {
        std::cout << "[ OK ] " << name << ": b_g=" << bg
                  << ", b_g'=" << bgp << '\n';
    } else {
        std::cout << "[FAIL] " << name << ": got (" << bg << ", " << bgp
                  << "), expected (" << expected_bg << ", " << expected_bgp
                  << ")\n";
        ++failures;
    }
}

void check_path_case(const std::string& name, int n,
                     const std::vector<std::pair<int, int>>& edges,
                     int starter, const std::vector<int>& expected) {
    BurningGame solver(n);
    solver.set_edges(edges);
    solver.solve();
    std::vector<int> path = solver.optimal_path(starter);
    if (path == expected) {
        std::cout << "[ OK ] " << name << '\n';
    } else {
        std::cout << "[FAIL] " << name << ": got moves";
        for (int v : path) std::cout << ' ' << v;
        std::cout << ", expected";
        for (int v : expected) std::cout << ' ' << v;
        std::cout << '\n';
        ++failures;
    }
}

void brute_force_cross_check() {
    int checked = 0;

    for (int n = 1; n <= 5; ++n) {
        const int E = n * (n - 1) / 2;
        const uint64_t total = 1ULL << E;

        for (uint64_t edge_mask = 0; edge_mask < total; ++edge_mask) {
            std::vector<std::pair<int, int>> edges;
            std::vector<uint32_t> adj(n, 0u);

            int bit = 0;
            for (int i = 0; i < n; ++i) {
                for (int j = i + 1; j < n; ++j, ++bit) {
                    if (edge_mask & (1ULL << bit)) {
                        edges.emplace_back(i, j);
                        adj[i] |= (uint32_t(1) << j);
                        adj[j] |= (uint32_t(1) << i);
                    }
                }
            }

            const uint32_t full = (uint32_t(1) << n) - 1u;
            int expected_bg = naive_value(adj, full, 0u, 0);
            int expected_bgp = naive_value(adj, full, 0u, 1);

            BurningGame solver(n);
            solver.set_edges(edges);
            auto [bg, bgp] = solver.solve();

            if (bg != expected_bg || bgp != expected_bgp) {
                std::cout << "[FAIL] brute-force n=" << n
                          << ", edge_mask=" << edge_mask
                          << ": memo=(" << bg << ", " << bgp
                          << "), naive=(" << expected_bg << ", "
                          << expected_bgp << ")\n";
                ++failures;
            }
            ++checked;
        }
    }

    std::cout << "[ OK ] brute-force cross-check: " << checked
              << " labeled graphs with n <= 5\n";
}

}  // namespace

int main() {
    // Paths: regression values from an independent implementation of the
    // paper's round convention. P_n, n = 1..12.
    const int path_bg[13]  = {0, 1, 2, 2, 2, 3, 3, 3, 4, 4, 4, 4, 4};
    const int path_bgp[13] = {0, 1, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5};

    for (int n = 1; n <= 12; ++n) {
        check_case("path n=" + std::to_string(n), n, path_edges(n),
                   path_bg[n], path_bgp[n]);
    }

    // Larger paths: checks the n >= 20 behavior and b_g != b_g' asymmetry.
    check_case("path n=16", 16, path_edges(16), 5, 5);
    check_case("path n=20", 20, path_edges(20), 6, 6);
    check_case("path n=23", 23, path_edges(23), 6, 7);
    check_case("path n=24", 24, path_edges(24), 7, 7);

    // Stars K_{1,m}.
    for (int m = 1; m <= 10; ++m) {
        int expected_bgp = (m <= 2) ? 2 : 3;
        check_case("star K_{1," + std::to_string(m) + "}", m + 1,
                   star_edges(m), 2, expected_bgp);
    }

    // Spider with three legs of length 2 (n=7): b_g=3, b_g'=4.
    check_case("spider (2,2,2)", 7,
               {{0, 1}, {1, 2}, {0, 3}, {3, 4}, {0, 5}, {5, 6}}, 3, 4);

    // n=8 tree with b_g=4, b_g'=3.
    check_case("tree n=8 (b_g=4, b_g'=3)", 8,
               {{1, 0}, {1, 2}, {0, 5}, {2, 3}, {2, 4}, {5, 6}, {6, 7}},
               4, 3);

    // n=10 spider with legs 4,3,2: b_g=4, b_g'=5.
    check_case("spider (4,3,2)", 10,
               {{1, 0}, {1, 2}, {0, 5}, {0, 8}, {2, 3}, {3, 4},
                {5, 6}, {6, 7}, {8, 9}}, 4, 5);

    // Optimal-path reconstruction (smallest vertex among optimal moves).
    check_path_case("P4 Burner-start path", 4, path_edges(4), 0, {1, 3});
    check_path_case("P4 Staller-start path", 4, path_edges(4), 1, {0, 2});
    check_path_case("K_{1,3} Burner-start path", 4, star_edges(3), 0, {0});
    check_path_case("K_{1,3} Staller-start path", 4, star_edges(3), 1, {1, 2});

    // Independent, memo-free minimax on every labeled graph with n <= 5.
    brute_force_cross_check();

    if (failures == 0) {
        std::cout << "\nAll tests passed.\n";
        return 0;
    }
    std::cout << "\n" << failures << " test(s) failed.\n";
    return 1;
}
