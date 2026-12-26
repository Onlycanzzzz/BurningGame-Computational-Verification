#include "burning_game.hpp"

#include <cstdint>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

std::vector<uint32_t> build_adj(int n,
                                const std::vector<std::pair<int, int>>& edges) {
    std::vector<uint32_t> adj(n, 0u);
    for (auto [u, v] : edges) {
        adj[u] |= (uint32_t(1) << v);
        adj[v] |= (uint32_t(1) << u);
    }
    return adj;
}

uint32_t spread_mask(uint32_t mask, const std::vector<uint32_t>& adj) {
    uint32_t s = mask;
    for (uint32_t m = mask; m; m &= (m - 1u)) {
        s |= adj[__builtin_ctz(m)];
    }
    return s;
}

std::string set_string(uint32_t mask) {
    std::string out = "{";
    bool first = true;
    while (mask) {
        int v = __builtin_ctz(mask);
        mask &= (mask - 1u);
        if (!first) out += ", ";
        first = false;
        out += std::to_string(v);
    }
    out += "}";
    return out;
}

void print_trace(int n, const std::vector<std::pair<int, int>>& edges,
                 int starter, const std::vector<int>& path) {
    std::vector<uint32_t> adj = build_adj(n, edges);
    const uint32_t full = (uint32_t(1) << n) - 1u;

    std::cout << (starter == 0 ? "  burner-start trace:\n"
                               : "  staller-start trace:\n");

    uint32_t burned = 0u;
    int turn = starter;
    int round = 1;
    size_t move_i = 0;

    while (true) {
        uint32_t after_spread = spread_mask(burned, adj);

        if (after_spread == full) {
            std::cout << "    round " << round << ": spread -> "
                      << set_string(after_spread)
                      << "; all burned; end\n";
            break;
        }

        int v = path[move_i++];
        uint32_t after_select = after_spread | (uint32_t(1) << v);

        std::cout << "    round " << round << ": spread -> "
                  << set_string(after_spread) << "; "
                  << (turn == 0 ? "Burner" : "Staller") << " selects " << v
                  << "; burned -> " << set_string(after_select);

        if (after_select == full) {
            std::cout << "; end\n";
            break;
        }
        std::cout << '\n';

        burned = after_select;
        turn ^= 1;
        ++round;
    }
}

}  // namespace

int main(int argc, char** argv) {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    bool print_path = false;
    bool want_trace = false;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--path" || arg == "-p") {
            print_path = true;
        } else if (arg == "--trace" || arg == "-t") {
            want_trace = true;
        }
    }

    int T;
    if (!(std::cin >> T)) {
        return 0;
    }

    std::unique_ptr<BurningGame> solver;
    int current_n = -1;
    int graph_no = 0;

    while (T--) {
        ++graph_no;
        int n, m;
        if (!(std::cin >> n >> m)) {
            std::cerr << "error: graph " << graph_no
                      << ": expected n m, input ended early\n";
            return 1;
        }

        std::vector<std::pair<int, int>> edges;
        edges.reserve(m);
        for (int i = 0; i < m; ++i) {
            int u, v;
            if (!(std::cin >> u >> v)) {
                std::cerr << "error: graph " << graph_no << ": expected "
                          << m << " edges, but input ended after " << i
                          << " edges\n";
                return 1;
            }
            edges.emplace_back(u, v);
        }

        try {
            if (!solver || current_n != n) {
                solver = std::make_unique<BurningGame>(n);
                current_n = n;
            }
            solver->set_edges(edges);
            auto [bg, bgp] = solver->solve();
            std::cout << bg << ' ' << bgp << '\n';

            if (print_path || want_trace) {
                std::vector<int> burner_path = solver->optimal_path(0);
                std::vector<int> staller_path = solver->optimal_path(1);

                if (print_path) {
                    std::cout << "  burner-start:";
                    for (int v : burner_path) {
                        std::cout << ' ' << v;
                    }
                    std::cout << '\n';

                    std::cout << "  staller-start:";
                    for (int v : staller_path) {
                        std::cout << ' ' << v;
                    }
                    std::cout << '\n';
                }

                if (want_trace) {
                    print_trace(n, edges, 0, burner_path);
                    print_trace(n, edges, 1, staller_path);
                }
            }
        } catch (const std::exception& e) {
            std::cerr << "error: graph " << graph_no << ": " << e.what()
                      << '\n';
            return 1;
        }
    }

    return 0;
}
