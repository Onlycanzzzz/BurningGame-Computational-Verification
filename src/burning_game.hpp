#ifndef BURNING_GAME_HPP
#define BURNING_GAME_HPP

#include <algorithm>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

// Exact minimax for the burning game of Chiarelli et al., arXiv:2409.11328.
//
// Round convention (same as the paper):
//   round 1: no spreading (nothing is burned yet), then a player selects a vertex
//   later rounds: spreading phase first, then selection phase
//   the game ends in the first round in which all vertices are burned
//   Burner minimizes the number of rounds, Staller maximizes it.
//
// turn = 0  -> Burner, turn = 1 -> Staller
class BurningGame {
public:
    explicit BurningGame(int n) : n_(n) {
        if (n_ < 1 || n_ > 26) {
            throw std::invalid_argument("n must be in [1, 26]");
        }
        full_ = (uint32_t(1) << n_) - 1u;
        adj_.assign(n_, 0u);
        memo_.assign(size_t(2) * (size_t(1) << n_), int8_t(-1));
        touched_.reserve(1024);
    }

    void set_edges(const std::vector<std::pair<int, int>>& edges) {
        reset_memo();
        std::fill(adj_.begin(), adj_.end(), 0u);
        for (auto [u, v] : edges) {
            if (u < 0 || v < 0 || u >= n_ || v >= n_ || u == v) {
                throw std::invalid_argument(
                    "invalid edge (" + std::to_string(u) + ", " +
                    std::to_string(v) + "); vertices must be in [0, " +
                    std::to_string(n_ - 1) + "] and distinct");
            }
            adj_[u] |= (uint32_t(1) << v);
            adj_[v] |= (uint32_t(1) << u);
        }
    }

    // Returns {b_g, b_g'}.
    std::pair<int, int> solve() {
        int bg = value(0u, 0);
        int bgp = value(0u, 1);
        return {bg, bgp};
    }

    int value_of(uint32_t mask, int turn) {
        return value(mask, turn);
    }

    // All moves that attain the minimax value from the given state.
    // The state is (burned set at the end of the previous selection phase, turn).
    std::vector<int> optimal_moves(uint32_t mask, int turn) {
        int target = value(mask, turn);
        uint32_t s = spread(mask);
        std::vector<int> moves;
        if (s == full_) {
            return moves;
        }
        uint32_t unburned = full_ & ~s;
        while (unburned) {
            uint32_t b = unburned & (~unburned + 1u);
            uint32_t next = s | b;
            int val = (next == full_) ? 1 : 1 + value(next, turn ^ 1);
            if (val == target) {
                moves.push_back(__builtin_ctz(b));
            }
            unburned ^= b;
        }
        return moves;
    }

    uint32_t spread_mask(uint32_t mask) const {
        return spread(mask);
    }

    uint32_t full_mask() const {
        return full_;
    }

    // One optimal line of play. Consecutive entries alternate players,
    // starting with `starter` (0 = Burner, 1 = Staller). Among optimal moves,
    // the smallest vertex index is chosen. The number of moves can be smaller
    // than the number of rounds if the final round ended during spreading.
    std::vector<int> optimal_path(int starter) {
        std::vector<int> moves;
        uint32_t mask = 0u;
        int turn = starter;

        while (true) {
            uint32_t s = spread(mask);
            if (s == full_) {
                break;
            }

            int target = value(mask, turn);
            uint32_t unburned = full_ & ~s;
            int chosen = -1;
            uint32_t chosen_bit = 0u;

            while (unburned) {
                uint32_t b = unburned & (~unburned + 1u);
                uint32_t next = s | b;
                int val = (next == full_) ? 1 : 1 + value(next, turn ^ 1);
                if (val == target) {
                    chosen = __builtin_ctz(b);
                    chosen_bit = b;
                    break;
                }
                unburned ^= b;
            }

            moves.push_back(chosen);
            mask = s | chosen_bit;
            turn ^= 1;
        }

        return moves;
    }

private:
    int n_;
    uint32_t full_;
    std::vector<uint32_t> adj_;
    std::vector<int8_t> memo_;
    std::vector<uint32_t> touched_;

    void reset_memo() {
        for (uint32_t idx : touched_) {
            memo_[idx] = int8_t(-1);
        }
        touched_.clear();
    }

    uint32_t spread(uint32_t mask) const {
        uint32_t s = mask;
        for (uint32_t m = mask; m; m &= (m - 1u)) {
            s |= adj_[__builtin_ctz(m)];
        }
        return s;
    }

    int value(uint32_t mask, int turn) {
        // Spreading phase.
        uint32_t s = spread(mask);

        if (s == full_) {
            return 1;
        }

        size_t idx = (size_t(mask) << 1) | size_t(turn);
        if (memo_[idx] != int8_t(-1)) {
            return memo_[idx];
        }

        int best = (turn == 0) ? std::numeric_limits<int>::max() : -1;
        uint32_t unburned = full_ & ~s;

        while (unburned) {
            uint32_t b = unburned & (~unburned + 1u);
            uint32_t next = s | b;
            int val = (next == full_) ? 1 : 1 + value(next, turn ^ 1);
            if (turn == 0) {
                if (val < best) best = val;
            } else {
                if (val > best) best = val;
            }
            unburned ^= b;
        }

        memo_[idx] = int8_t(best);
        touched_.push_back(static_cast<uint32_t>(idx));
        return best;
    }
};

#endif
