#pragma once

#include "chushogi/board.hpp"
#include <chrono>
#include <cstdint>
#include <stop_token>

namespace chushogi::ai {
enum class Level { Easy, Normal, Deep, Long };
struct Limits {
    int depth;
    int exchanges;
    std::chrono::milliseconds time;
    int endgame_depth = 0; // optional deeper cap for sparse positions
};
Limits limits(Level level);

struct Result {
    std::optional<Move> move;
    int depth = 0;
    std::uint64_t nodes = 0;
};

// Search on an independent copy, including repetition and lion-capture history.
// On timeout use the last completed iteration. Cancellation discards all results.
Result search(Game game, Limits limits, std::stop_token stop = {});

struct Opponent {
    Side side;
    Level level;
    std::size_t start; // Never undo past the point where the computer took over.
    std::size_t next_offer = 0; // Earliest ply for another unsolicited draw offer.
    bool to_move(const Game& game) const;
    bool accepts_draw(const Game& game) const;
    bool offer_after_move(const Game& game);
    bool can_undo(const Game& game) const;
    bool undo(Game& game) const;
};
} // namespace chushogi::ai
