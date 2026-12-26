#include "burning_game.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <queue>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace {

struct Features {
    std::vector<int> d;
    std::vector<int> comp;
    std::vector<int> comp_size;
    std::vector<int> comp_sizes;
    std::vector<int> height;
    double sum_d = 0.0;
    double sum_height = 0.0;
    double sum_center = 0.0;
    double sum_leaf = 0.0;
    double sum_parity = 0.0;
};

enum class CType { DIST, HEIGHT, COMP_VERTEX, COMP_LEVEL, CENTER_LEAF, PARITY };

struct Config {
    std::string name;
    CType type;
    double p1;
    double p2;
};

struct Stats {
    long long total = 0;
    long long any = 0;
    long long exact = 0;
    long long subset = 0;
    long long det_ok = 0;
    long long singleton = 0;
    long long singleton_opt = 0;
};

uint64_t state_key(uint32_t mask, int turn) {
    return (uint64_t(mask) << 1) | uint64_t(turn);
}

std::string list_mask(uint32_t mask) {
    std::ostringstream out;
    out << "[";
    bool first = true;
    while (mask) {
        int v = __builtin_ctz(mask);
        mask &= mask - 1u;
        if (!first) out << " ";
        first = false;
        out << v;
    }
    out << "]";
    return out.str();
}

int popcount(uint32_t x) { return __builtin_popcount(x); }

std::vector<int> bfs_dist(const std::vector<uint32_t>& adj,
                          uint32_t sources,
                          int n) {
    const int INF = 1000000;
    std::vector<int> d(n, INF);
    std::queue<int> q;
    for (int v = 0; v < n; ++v) {
        if (sources & (uint32_t(1) << v)) {
            d[v] = 0;
            q.push(v);
        }
    }
    while (!q.empty()) {
        int v = q.front();
        q.pop();
        uint32_t m = adj[v];
        while (m) {
            int u = __builtin_ctz(m);
            m &= m - 1u;
            if (d[u] > d[v] + 1) {
                d[u] = d[v] + 1;
                q.push(u);
            }
        }
    }
    return d;
}

std::vector<std::vector<int>> all_pairs(const std::vector<uint32_t>& adj,
                                        int n) {
    std::vector<std::vector<int>> out(n);
    for (int s = 0; s < n; ++s) {
        out[s] = bfs_dist(adj, uint32_t(1) << s, n);
    }
    return out;
}

std::vector<Config> make_configs() {
    std::vector<Config> out;
    out.push_back({"dist", CType::DIST, 0, 0});
    for (double a : {0.5, 1.0, 2.0}) {
        out.push_back({"height(" + std::to_string(a) + ")", CType::HEIGHT, a, 0});
    }
    for (auto [a, b] : std::vector<std::pair<double, double>>{
             {0.5, 1.0}, {1.0, 1.0}, {0.5, 0.5}, {1.0, 0.5}}) {
        out.push_back({"comp_vertex(" + std::to_string(a) + "," +
                           std::to_string(b) + ")",
                       CType::COMP_VERTEX, a, b});
    }
    for (auto [a, b] : std::vector<std::pair<double, double>>{
             {0.5, 0.5}, {1.0, 0.5}, {0.5, 1.0}, {1.0, 1.0}}) {
        out.push_back({"comp_level(" + std::to_string(a) + "," +
                           std::to_string(b) + ")",
                       CType::COMP_LEVEL, a, b});
    }
    for (auto [a, b] : std::vector<std::pair<double, double>>{
             {0.5, 0.0}, {0.0, 0.5}, {0.5, 0.5}, {1.0, 0.5}, {0.5, 1.0}}) {
        out.push_back({"center_leaf(" + std::to_string(a) + "," +
                           std::to_string(b) + ")",
                       CType::CENTER_LEAF, a, b});
    }
    for (double a : {0.5, 1.0, 2.0}) {
        out.push_back({"parity(" + std::to_string(a) + ")", CType::PARITY, a, 0});
    }
    return out;
}

double eval_config(const Features& f, const Config& c) {
    double v = f.sum_d;
    switch (c.type) {
        case CType::DIST:
            return v;
        case CType::HEIGHT:
            return v + c.p1 * f.sum_height;
        case CType::COMP_VERTEX: {
            double s = 0.0;
            for (int x : f.comp_size) {
                if (x > 0) s += std::pow(double(x), c.p2);
            }
            return v + c.p1 * s;
        }
        case CType::COMP_LEVEL: {
            double s = 0.0;
            for (int x : f.comp_sizes) {
                s += std::pow(double(x), c.p2);
            }
            return v + c.p1 * s;
        }
        case CType::CENTER_LEAF:
            return v + c.p1 * f.sum_center + c.p2 * f.sum_leaf;
        case CType::PARITY:
            return v + c.p1 * f.sum_parity;
    }
    return v;
}

}  // namespace

int main(int argc, char** argv) {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    bool all_states = false;
    bool dump_failures = false;
    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "--all") all_states = true;
        if (std::string(argv[i]) == "--dump-failures") dump_failures = true;
    }

    int T;
    if (!(std::cin >> T)) return 0;

    std::vector<Config> configs = make_configs();
    std::vector<std::vector<Stats>> stats(
        configs.size(), std::vector<Stats>(2));
    std::vector<std::vector<Stats>> first_stats(
        configs.size(), std::vector<Stats>(2));
    std::vector<std::string> failure_lines;

    std::unique_ptr<BurningGame> solver;
    int current_n = -1;
    int graph_no = 0;

    while (T--) {
        ++graph_no;
        int n, m;
        if (!(std::cin >> n >> m)) return 1;
        std::vector<std::pair<int, int>> edges;
        edges.reserve(m);
        for (int i = 0; i < m; ++i) {
            int u, v;
            std::cin >> u >> v;
            edges.emplace_back(u, v);
        }
        if (!solver || current_n != n) {
            solver = std::make_unique<BurningGame>(n);
            current_n = n;
        }
        solver->set_edges(edges);
        solver->solve();

        std::vector<uint32_t> adj(n, 0);
        for (auto [u, v] : edges) {
            adj[u] |= uint32_t(1) << v;
            adj[v] |= uint32_t(1) << u;
        }
        auto ap = all_pairs(adj, n);

        // Leaves and centers in the original tree.
        uint32_t leaf_mask = 0;
        uint32_t branch_mask = 0;
        for (int v = 0; v < n; ++v) {
            if (popcount(adj[v]) == 1) leaf_mask |= uint32_t(1) << v;
            if (popcount(adj[v]) >= 3) branch_mask |= uint32_t(1) << v;
        }
        uint32_t center_mask = branch_mask;
        if (center_mask == 0) {
            int best = 1000000;
            for (int v = 0; v < n; ++v) {
                int ecc = 0;
                for (int u = 0; u < n; ++u) ecc = std::max(ecc, ap[v][u]);
                best = std::min(best, ecc);
            }
            for (int v = 0; v < n; ++v) {
                int ecc = 0;
                for (int u = 0; u < n; ++u) ecc = std::max(ecc, ap[v][u]);
                if (ecc == best) center_mask |= uint32_t(1) << v;
            }
        }
        std::vector<int> d_center(n, 0), d_leaf(n, 0);
        for (int v = 0; v < n; ++v) {
            int dc = 1000000, dl = 1000000;
            for (int u = 0; u < n; ++u) {
                if (center_mask & (uint32_t(1) << u)) dc = std::min(dc, ap[v][u]);
                if (leaf_mask & (uint32_t(1) << u)) dl = std::min(dl, ap[v][u]);
            }
            d_center[v] = dc;
            d_leaf[v] = dl;
        }

        uint32_t full = solver->full_mask();
        std::unordered_map<uint32_t, Features> feat_cache;

        auto get_features = [&](uint32_t s) -> const Features& {
            auto it = feat_cache.find(s);
            if (it != feat_cache.end()) return it->second;

            Features f;
            f.d.assign(n, 0);
            f.comp.assign(n, 0);
            f.comp_size.assign(n, 0);
            f.height.assign(n, 0);
            if (s == full) {
                auto [ins, _] = feat_cache.emplace(s, std::move(f));
                return ins->second;
            }
            uint32_t unburned = full & ~s;
            for (int v = 0; v < n; ++v) {
                if (!(unburned & (uint32_t(1) << v))) continue;
                int dmin = 1000000;
                for (int u = 0; u < n; ++u) {
                    if (s & (uint32_t(1) << u)) dmin = std::min(dmin, ap[v][u]);
                }
                f.d[v] = dmin;
                f.sum_d += dmin;
                f.sum_center += d_center[v];
                f.sum_leaf += d_leaf[v];
                f.sum_parity += (dmin & 1);
            }

            int comp_id = 0;
            uint32_t rem = unburned;
            while (rem) {
                int start = __builtin_ctz(rem);
                std::vector<int> verts;
                std::queue<int> q;
                q.push(start);
                rem &= ~(uint32_t(1) << start);
                while (!q.empty()) {
                    int v = q.front();
                    q.pop();
                    verts.push_back(v);
                    uint32_t nb = adj[v];
                    while (nb) {
                        int u = __builtin_ctz(nb);
                        nb &= nb - 1u;
                        if (rem & (uint32_t(1) << u)) {
                            rem &= ~(uint32_t(1) << u);
                            q.push(u);
                        }
                    }
                }
                ++comp_id;
                int sz = static_cast<int>(verts.size());
                f.comp_sizes.push_back(sz);
                for (int v : verts) {
                    f.comp[v] = comp_id;
                    f.comp_size[v] = sz;
                    int h = 0;
                    for (int u : verts) h = std::max(h, ap[v][u]);
                    f.height[v] = h;
                    f.sum_height += h;
                }
            }
            auto [ins, _] = feat_cache.emplace(s, std::move(f));
            return ins->second;
        };

        std::unordered_set<uint64_t> states;
        for (int starter = 0; starter <= 1; ++starter) {
            std::queue<uint64_t> q;
            states.insert(state_key(0u, starter));
            q.push(state_key(0u, starter));
            while (!q.empty()) {
                uint64_t k = q.front();
                q.pop();
                uint32_t mask = uint32_t(k >> 1);
                int turn = int(k & 1u);
                uint32_t s = solver->spread_mask(mask);
                if (s == full) continue;
                uint32_t un = full & ~s;
                while (un) {
                    uint32_t b = un & (~un + 1u);
                    uint32_t next = s | b;
                    if (next != full) {
                        uint64_t nk = state_key(next, turn ^ 1);
                        if (states.insert(nk).second) q.push(nk);
                    }
                    un ^= b;
                }
            }
        }

        for (uint64_t k : states) {
            uint32_t mask = uint32_t(k >> 1);
            int turn = int(k & 1u);
            uint32_t s = solver->spread_mask(mask);
            if (s == full) continue;
            std::vector<int> opt = solver->optimal_moves(mask, turn);
            if (opt.empty()) continue;
            uint32_t opt_mask = 0;
            for (int v : opt) opt_mask |= uint32_t(1) << v;

            uint32_t un = full & ~s;
            std::vector<int> legal;
            while (un) {
                int v = __builtin_ctz(un);
                un &= un - 1u;
                legal.push_back(v);
            }

            std::vector<std::vector<double>> vals(configs.size(),
                                                   std::vector<double>(legal.size()));
            for (size_t j = 0; j < legal.size(); ++j) {
                int v = legal[j];
                uint32_t s_next = solver->spread_mask(s | (uint32_t(1) << v));
                const Features& f = get_features(s_next);
                for (size_t ci = 0; ci < configs.size(); ++ci) {
                    vals[ci][j] = eval_config(f, configs[ci]);
                }
            }
            for (size_t ci = 0; ci < configs.size(); ++ci) {
                bool burner = (turn == 0);
                double best = burner ? std::numeric_limits<double>::infinity()
                                     : -std::numeric_limits<double>::infinity();
                for (double x : vals[ci]) {
                    if (burner) best = std::min(best, x);
                    else best = std::max(best, x);
                }
                uint32_t cand_mask = 0;
                for (size_t j = 0; j < legal.size(); ++j) {
                    if (vals[ci][j] == best) cand_mask |= uint32_t(1) << legal[j];
                }
                Stats& st = stats[ci][turn];
                ++st.total;
                if (cand_mask & opt_mask) ++st.any;
                if (cand_mask == opt_mask) ++st.exact;
                if ((cand_mask & ~opt_mask) == 0) ++st.subset;
                int chosen = __builtin_ctz(cand_mask);
                if (opt_mask & (uint32_t(1) << chosen)) ++st.det_ok;
                if (__builtin_popcount(cand_mask) == 1) {
                    ++st.singleton;
                    if (opt_mask & cand_mask) ++st.singleton_opt;
                }
                if (dump_failures && ci == 0) {
                    bool any = (cand_mask & opt_mask) != 0;
                    bool det = (opt_mask & (uint32_t(1) << chosen)) != 0;
                    if (!any || !det) {
                        std::ostringstream out;
                        out << graph_no << "," << n << ","
                            << (turn == 0 ? "B" : "S") << ","
                            << (mask == 0u ? "first" : "later") << ","
                            << mask << "," << s << ","
                            << list_mask(opt_mask) << ","
                            << list_mask(cand_mask) << "," << chosen << ","
                            << (any ? 1 : 0) << "," << (det ? 1 : 0);
                        failure_lines.push_back(out.str());
                    }
                }
                if (mask == 0u) {
                    Stats& fs = first_stats[ci][turn];
                    ++fs.total;
                    if (cand_mask & opt_mask) ++fs.any;
                    if (cand_mask == opt_mask) ++fs.exact;
                    if ((cand_mask & ~opt_mask) == 0) ++fs.subset;
                    if (opt_mask & (uint32_t(1) << chosen)) ++fs.det_ok;
                    if (__builtin_popcount(cand_mask) == 1) {
                        ++fs.singleton;
                        if (opt_mask & cand_mask) ++fs.singleton_opt;
                    }
                }
            }
        }
        (void)graph_no;
    }

    std::cout << "config,turn,states,match_any,match_any_pct,"
                 "match_exact,match_exact_pct,cand_subset,cand_subset_pct,"
                 "det_ok,det_ok_pct,singleton,singleton_opt\n";
    for (size_t ci = 0; ci < configs.size(); ++ci) {
        for (int turn = 0; turn <= 1; ++turn) {
            const Stats& st = stats[ci][turn];
            double any_pct = st.total ? 100.0 * double(st.any) / double(st.total) : 0.0;
            double exact_pct = st.total ? 100.0 * double(st.exact) / double(st.total) : 0.0;
            double subset_pct = st.total ? 100.0 * double(st.subset) / double(st.total) : 0.0;
            double det_pct = st.total ? 100.0 * double(st.det_ok) / double(st.total) : 0.0;
            std::cout << configs[ci].name << "," << (turn == 0 ? "B" : "S")
                      << "," << st.total << "," << st.any << "," << any_pct
                      << "," << st.exact << "," << exact_pct
                      << "," << st.subset << "," << subset_pct
                      << "," << st.det_ok << "," << det_pct
                      << "," << st.singleton << "," << st.singleton_opt
                      << "\n";
        }
    }

    std::cout << "\nFIRST_MOVE_STATS\n";
    std::cout << "config,turn,states,match_any,match_exact,cand_subset,det_ok,"
                 "singleton,singleton_opt\n";
    for (size_t ci = 0; ci < configs.size(); ++ci) {
        for (int turn = 0; turn <= 1; ++turn) {
            const Stats& st = first_stats[ci][turn];
            std::cout << configs[ci].name << "," << (turn == 0 ? "B" : "S")
                      << "," << st.total << "," << st.any << "," << st.exact
                      << "," << st.subset << "," << st.det_ok
                      << "," << st.singleton << "," << st.singleton_opt
                      << "\n";
        }
    }
    if (dump_failures) {
        std::cout << "\nFAILURES_DIST\n";
        std::cout << "graph,n,turn,when,mask,spread,opt_moves,cand_moves,"
                     "chosen,match_any,det_ok\n";
        for (const std::string& line : failure_lines) {
            std::cout << line << "\n";
        }
    }
    (void)all_states;
    return 0;
}
