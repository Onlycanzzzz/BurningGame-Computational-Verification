#include "burning_game.hpp"

#include <algorithm>
#include <cstdint>
#include <functional>
#include <iomanip>
#include <iostream>
#include <map>
#include <memory>
#include <queue>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace {

uint64_t state_key(uint32_t mask, int turn) {
    return (uint64_t(mask) << 1) | uint64_t(turn);
}

struct PolicyStats {
    long long states = 0;
    long long multi = 0;
    long long opt_total = 0;
    std::map<int, long long> hist;
};

struct RunStats {
    long long raw_states = 0;
    long long after_states = 0;
    PolicyStats by_turn[2];
};

void add_to_set(std::unordered_set<uint64_t>& seen,
                std::queue<uint64_t>& q,
                uint32_t mask,
                int turn) {
    uint64_t k = state_key(mask, turn);
    if (seen.insert(k).second) {
        q.push(k);
    }
}

RunStats analyse_start(BurningGame& solver, int starter) {
    const uint32_t full = solver.full_mask();
    std::unordered_set<uint64_t> seen;
    std::queue<uint64_t> q;
    add_to_set(seen, q, 0u, starter);

    while (!q.empty()) {
        uint64_t k = q.front();
        q.pop();
        uint32_t mask = uint32_t(k >> 1);
        int turn = int(k & 1u);
        uint32_t s = solver.spread_mask(mask);
        if (s == full) {
            continue;
        }
        uint32_t unburned = full & ~s;
        while (unburned) {
            uint32_t b = unburned & (~unburned + 1u);
            uint32_t next = s | b;
            if (next != full) {
                add_to_set(seen, q, next, turn ^ 1);
            }
            unburned ^= b;
        }
    }

    RunStats out;
    out.raw_states = static_cast<long long>(seen.size());
    std::unordered_set<uint64_t> after_seen;

    for (uint64_t k : seen) {
        uint32_t mask = uint32_t(k >> 1);
        int turn = int(k & 1u);
        uint32_t s = solver.spread_mask(mask);
        after_seen.insert(state_key(s, turn));
        if (s == full) {
            continue;
        }
        std::vector<int> moves = solver.optimal_moves(mask, turn);
        PolicyStats& ps = out.by_turn[turn];
        ++ps.states;
        ps.opt_total += static_cast<long long>(moves.size());
        ps.hist[static_cast<int>(moves.size())]++;
        if (moves.size() > 1) {
            ++ps.multi;
        }
    }
    out.after_states = static_cast<long long>(after_seen.size());
    return out;
}

// State space needed to certify a one-sided strategy: one player's
// deterministic optimal machine is fixed, the other player may play anything.
std::pair<long long, long long> fixed_policy_states(BurningGame& solver,
                                                    int starter,
                                                    int fixed_turn) {
    const uint32_t full = solver.full_mask();
    std::unordered_set<uint64_t> seen;
    std::queue<uint64_t> q;
    add_to_set(seen, q, 0u, starter);

    while (!q.empty()) {
        uint64_t k = q.front();
        q.pop();
        uint32_t mask = uint32_t(k >> 1);
        int turn = int(k & 1u);
        uint32_t s = solver.spread_mask(mask);
        if (s == full) {
            continue;
        }
        if (turn == fixed_turn) {
            std::vector<int> moves = solver.optimal_moves(mask, turn);
            int v = moves.front();
            uint32_t next = s | (uint32_t(1) << v);
            if (next != full) {
                add_to_set(seen, q, next, turn ^ 1);
            }
        } else {
            uint32_t unburned = full & ~s;
            while (unburned) {
                uint32_t b = unburned & (~unburned + 1u);
                uint32_t next = s | b;
                if (next != full) {
                    add_to_set(seen, q, next, turn ^ 1);
                }
                unburned ^= b;
            }
        }
    }

    std::unordered_set<uint64_t> after_seen;
    for (uint64_t k : seen) {
        uint32_t mask = uint32_t(k >> 1);
        int turn = int(k & 1u);
        after_seen.insert(state_key(solver.spread_mask(mask), turn));
    }
    return {static_cast<long long>(seen.size()),
            static_cast<long long>(after_seen.size())};
}

// Value when one player's policy is fixed to the smallest optimal move,
// and the other player is fully adversarial.
int restricted_value(BurningGame& solver,
                     int starter,
                     int fixed_turn) {
    const uint32_t full = solver.full_mask();
    std::unordered_map<uint64_t, int> memo;

    std::function<int(uint32_t, int)> rec =
        [&](uint32_t mask, int turn) -> int {
        uint32_t s = solver.spread_mask(mask);
        if (s == full) {
            return 1;
        }
        uint64_t key = state_key(mask, turn);
        auto it = memo.find(key);
        if (it != memo.end()) {
            return it->second;
        }

        int best = (turn == 0) ? 1000000 : -1;
        if (turn == fixed_turn) {
            std::vector<int> moves = solver.optimal_moves(mask, turn);
            int chosen = moves.front();  // deterministic machine: smallest index
            uint32_t b = uint32_t(1) << chosen;
            uint32_t next = s | b;
            int val = (next == full) ? 1 : 1 + rec(next, turn ^ 1);
            best = val;
        } else {
            uint32_t unburned = full & ~s;
            while (unburned) {
                uint32_t b = unburned & (~unburned + 1u);
                uint32_t next = s | b;
                int val = (next == full) ? 1 : 1 + rec(next, turn ^ 1);
                if (turn == 0) {
                    best = std::min(best, val);
                } else {
                    best = std::max(best, val);
                }
                unburned ^= b;
            }
        }
        memo[key] = best;
        return best;
    };

    return rec(0u, starter);
}

std::vector<int> collide(BurningGame& solver, int starter) {
    const uint32_t full = solver.full_mask();
    std::vector<int> moves;
    uint32_t mask = 0u;
    int turn = starter;
    while (true) {
        uint32_t s = solver.spread_mask(mask);
        if (s == full) {
            break;
        }
        std::vector<int> optimal = solver.optimal_moves(mask, turn);
        int v = optimal.front();
        moves.push_back(v);
        mask = s | (uint32_t(1) << v);
        turn ^= 1;
    }
    return moves;
}

void print_policy_stats(const char* label, const PolicyStats& ps) {
    std::cout << label << " states=" << ps.states
              << " multi=" << ps.multi;
    if (ps.states > 0) {
        std::cout << " avg_opt="
                  << (double(ps.opt_total) / double(ps.states));
    } else {
        std::cout << " avg_opt=0";
    }
    std::cout << " hist={";
    bool first = true;
    for (auto [moves, count] : ps.hist) {
        if (!first) std::cout << ",";
        first = false;
        std::cout << moves << ":" << count;
    }
    std::cout << "}";
}

}  // namespace

int main(int argc, char** argv) {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    bool print_collision = false;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--collision" || arg == "-c") {
            print_collision = true;
        }
    }

    int T;
    if (!(std::cin >> T)) {
        return 0;
    }

    std::unique_ptr<BurningGame> solver;
    int current_n = -1;
    int graph_no = 0;

    std::cout << "graph,starter,value,raw_states,after_states,"
                 "burner_states,burner_multi,burner_avg_opt,"
                 "staller_states,staller_multi,staller_avg_opt,"
                 "fixed_burner_val,fixed_staller_val,"
                 "fixed_burner_raw,fixed_burner_after,"
                 "fixed_staller_raw,fixed_staller_after\n";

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
                std::cerr << "error: graph " << graph_no
                          << ": expected " << m << " edges, ended after " << i
                          << "\n";
                return 1;
            }
            edges.emplace_back(u, v);
        }
        if (!solver || current_n != n) {
            solver = std::make_unique<BurningGame>(n);
            current_n = n;
        }
        solver->set_edges(edges);
        auto [bg, bgp] = solver->solve();

        for (int starter = 0; starter <= 1; ++starter) {
            int value = starter == 0 ? bg : bgp;
            RunStats st = analyse_start(*solver, starter);
            int fixed_burner = restricted_value(*solver, starter, 0);
            int fixed_staller = restricted_value(*solver, starter, 1);
            auto [fb_raw, fb_after] =
                fixed_policy_states(*solver, starter, 0);
            auto [fs_raw, fs_after] =
                fixed_policy_states(*solver, starter, 1);

            std::cout << graph_no << "," << (starter == 0 ? "B" : "S") << ","
                      << value << "," << st.raw_states << ","
                      << st.after_states << ","
                      << st.by_turn[0].states << ","
                      << st.by_turn[0].multi << ","
                      << (st.by_turn[0].states
                              ? double(st.by_turn[0].opt_total) /
                                    double(st.by_turn[0].states)
                              : 0.0)
                      << ","
                      << st.by_turn[1].states << ","
                      << st.by_turn[1].multi << ","
                      << (st.by_turn[1].states
                              ? double(st.by_turn[1].opt_total) /
                                    double(st.by_turn[1].states)
                              : 0.0)
                      << "," << fixed_burner << "," << fixed_staller
                      << "," << fb_raw << "," << fb_after
                      << "," << fs_raw << "," << fs_after << "\n";

            if (print_collision) {
                std::vector<int> path = collide(*solver, starter);
                std::cout << "  collision " << (starter == 0 ? "B" : "S")
                          << ":";
                for (int v : path) std::cout << " " << v;
                std::cout << "\n";
            }
        }
    }
    return 0;
}
