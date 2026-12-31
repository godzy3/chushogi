#include "chushogi/board.hpp"

#include <algorithm>
#include <cstdlib>

namespace chushogi {

std::optional<Kind> promotion_of(Kind kind) {
    using enum Kind;
    switch (kind) {
    case Pawn: return Tokin;
    case GoBetween: return PromotedGoBetween;
    case Copper: return PromotedCopper;
    case Silver: return PromotedSilver;
    case Gold: return PromotedGold;
    case Leopard: return PromotedLeopard;
    case Tiger: return FlyingStag;
    case Kirin: return PromotedKirin;
    case Phoenix: return PromotedPhoenix;
    case Lance: return WhiteHorse;
    case ReverseChariot: return Whale;
    case VerticalMover: return FlyingOx;
    case SideMover: return FreeBoar;
    case Bishop: return PromotedBishop;
    case Rook: return PromotedRook;
    case DragonHorse: return HornedFalcon;
    case DragonKing: return SoaringEagle;
    case Elephant: return Prince;
    default: return {};
    }
}

namespace {
bool lion(std::optional<Piece> p) {
    return p && (p->kind == Kind::Lion || p->kind == Kind::PromotedKirin);
}

bool royal(std::optional<Piece> p) {
    return p && (p->kind == Kind::King || p->kind == Kind::Prince);
}

bool minor(Piece p) {
    return p.kind == Kind::Pawn || p.kind == Kind::GoBetween;
}

bool can_promote(Piece piece, const Move& move, bool capture) {
    if (!promotion_of(piece.kind)) return false;
    auto rank = [&](Square s) { return piece.side == Side::Black ? s.y : board_size + 1 - s.y; };
    if (rank(move.from) > 4) return rank(move.to) <= 4;
    // 対面規定。退きながらの捕獲も可。最後段での救済は歩だけ。
    return capture || (piece.kind == Kind::Pawn && rank(move.to) == 1);
}

bool has_supported_lion(const Board& board, Side side) {
    for (int y = 1; y <= board_size; ++y)
        for (int x = 1; x <= board_size; ++x) {
            const Square s{x,y};
            auto piece = board.at(s);
            if (lion(piece) && piece->side == side && board.controls(side, s)) return true;
        }
    return false;
}

struct Army {
    int royals = 0;
    int live = 0;
    Square royal_square{};
    Square other{};
};

Army army(const Board& board, Side side) {
    Army info;
    for (int y = 1; y <= board_size; ++y) {
        for (int x = 1; x <= board_size; ++x) {
            const Square s{x,y};
            auto piece = board.at(s);
            if (!piece || piece->side != side) continue;
            if ((piece->kind == Kind::Pawn || piece->kind == Kind::Lance) &&
                y == (side == Side::Black ? 1 : board_size)) continue;
            ++info.live;
            if (royal(piece)) {
                if (info.royals == 1) info.other = info.royal_square;
                ++info.royals;
                info.royal_square = s;
            } else info.other = s;
        }
    }
    return info;
}

bool checked(const Board& board, Side side) {
    const Army info = army(board, side);
    return info.royals == 1 && board.controls(opposite(side), info.royal_square);
}

bool attacks(const Board& before, const Board& after, Side side, Move move) {
    if (before == after) return false;
    for (int y = 1; y <= board_size; ++y)
        for (int x = 1; x <= board_size; ++x) {
            const Square s{x,y};
            auto target = after.at(s);
            if (!target || target->side == side) continue;
            if (after.controls_from(move.to, s) ||
                (after.controls(side, s) && !before.controls(side, s))) return true;
        }
    return false;
}
} // namespace

bool Game::in_check() const {
    return checked(board(), turn());
}

// 総則六。第3周期の最後の手、またはその直前が仕掛けた側の変更期限。
bool Game::repeats(const Move& move, const Position& next) const {
    const auto n = ply() + 1;
    auto position_at = [&](std::size_t i) -> const Position& {
        if (i == n) return next;
        if (i == ply()) return position_;
        return history_.at(i).before;
    };
    for (std::size_t period = 2; period * 3 <= n + 1; period += 2) {
        if (position_at(n-period) != next) continue;
        for (std::size_t remaining = 0; remaining <= 1; ++remaining) {
            if (n + remaining < 3 * period) continue;
            const auto start = n + remaining - 3 * period;
            const auto& initial = position_at(start);
            if (initial != position_at(start+period) ||
                initial != position_at(start+2*period)) continue;
            bool matched = true;
            for (auto i = start + period; i < n; ++i) {
                const auto& earlier = history_[i-period];
                const auto& current = i == ply() ? move : history_[i].move;
                // じっとはどの空きマスを経由しても同一の手として扱う。
                const auto& after = position_at(i+1);
                if (current != earlier.move &&
                    !(earlier.before.board == position_at(i-period+1).board &&
                      current.from == current.to && after == position_at(i-period+1))) {
                    matched = false;
                    break;
                }
            }
            if (!matched) continue;
            bool all_checks[2]{true, true};
            bool any_attack[2]{};
            bool passes = true;
            for (std::size_t j = 0; j < period; ++j) {
                const auto& entry = history_[start+j];
                const auto& after = position_at(start+j+1).board;
                const auto side = entry.before.turn;
                if (entry.before.board != after) passes = false;
                if (!checked(after, opposite(side))) all_checks[j%2] = false;
                if (attacks(entry.before.board, after, side, entry.move)) any_attack[j%2] = true;
            }
            Side initiator = initial.turn;
            if (!passes && all_checks[0] != all_checks[1])
                initiator = all_checks[0] ? initial.turn : opposite(initial.turn);
            else if (!passes && any_attack[0] != any_attack[1])
                initiator = any_attack[0] ? initial.turn : opposite(initial.turn);
            if (turn() == initiator) return true;
        }
    }
    return false;
}

bool Game::has_defence() const {
    for (int y = 1; y <= board_size; ++y)
        for (int x = 1; x <= board_size; ++x) {
            const Square from{x,y};
            auto piece = board().at(from);
            if (!piece || piece->side != turn()) continue;
            for (auto move : board().moves_from(from)) {
                Position reply;
                for (bool promote : {false, true}) {
                    if (promote && !promotion_of(piece->kind)) continue;
                    move.promote = promote;
                    if (evaluate(move, reply) != MoveError::None) continue;
                    // 王手を解消する手、太子を作る手、相手の最後の玉を取る手。
                    if (!checked(reply.board, turn()) || !army(reply.board, reply.turn).royals)
                        return true;
                }
            }
        }
    return false;
}

void Game::adjudicate() {
    const auto us = army(board(), turn());
    const auto them = army(board(), opposite(turn()));
    // 任意局面のテストでは玉のない盤から始めることもできる。
    if (!us.royals && army(history_.back().before.board, turn()).royals) {
        ending_ = Ending::RoyalCapture;
        winner_ = opposite(turn());
        return;
    }
    if (!us.royals || !them.royals) return;
    if (us.royals == 1 && board().controls(opposite(turn()), us.royal_square) && !has_defence()) {
        ending_ = Ending::Checkmate;
        winner_ = opposite(turn());
        return;
    }
    // 総則二・九。直後に最後の一枚を取り返せる場合はその応手を待つ。
    if (us.live + them.live > 3) return;
    if (board().controls(turn(), them.royal_square)) return;
    if (us.live == 1 && them.live == 1) {
        ending_ = Ending::BareDraw;
        return;
    }
    const auto& stronger = us.live == 2 ? us : them;
    auto extra = stronger.other;
    if (minor(*board().at(extra))) return;
    if (them.live == 2 && board().controls(turn(), extra)) return;
    ending_ = Ending::MaterialWin;
    winner_ = us.live == 2 ? turn() : opposite(turn());
}

MoveError Game::evaluate(const Move& move, Position& next) const {
    auto mover = *board().at(move.from);
    const auto first = move.via ? board().at(*move.via) : std::nullopt;
    const auto last = move.from == move.to ? std::nullopt : board().at(move.to);
    const bool takes_lion = lion(first) || lion(last);
    const bool by_lion = lion(mover); // 成る前の駒で判定
    const bool extra_capture = by_lion && first && !minor(*first) && lion(last);
    const bool distant = std::max(std::abs(move.to.x - move.from.x),
                                   std::abs(move.to.y - move.from.y)) == 2;
    if (position_.counter_lion_ban && takes_lion && !by_lion) {
        const Side owner = opposite(turn());
        if ((lion(first) && board().controls(owner, *move.via)) ||
            (lion(last) && board().controls(owner, move.to)))
            return MoveError::CounterLion;
    }
    if (move.promote) {
        if (!can_promote(mover, move, first || last)) return MoveError::Promotion;
        mover.kind = *promotion_of(mover.kind);
    }

    next = {board(), opposite(turn()), false};
    next.board.apply_unchecked(move, mover);
    // 補足編ケース4。経由地の仲人が唯一の足でも、取る前の利きは有効。
    if (by_lion && lion(last) && distant && !extra_capture &&
        (board().controls(next.turn, move.to) || next.board.controls(next.turn, move.to)))
        return MoveError::ProtectedLion;
    next.counter_lion_ban = takes_lion && !by_lion && has_supported_lion(next.board, turn());
    // No drops or demotions: a capture or promotion cannot restore an earlier position.
    if (!first && !last && !move.promote && repeats(move, next)) return MoveError::Repetition;
    return MoveError::None;
}

std::vector<Move> Game::moves_from(Square from, Filter filter) const {
    if (ending_ != Ending::Ongoing || !from.valid()) return {};
    auto piece = board().at(from);
    if (!piece || piece->side != turn()) return {};
    std::vector<Move> result;
    Position next;
    const bool all = filter == Filter::All;
    for (auto move : board().moves_from(from)) {
        const bool capture = (move.via && board().at(*move.via)) ||
                             (move.to != from && board().at(move.to));
        if ((all || capture) && evaluate(move, next) == MoveError::None) result.push_back(move);
        if (can_promote(*piece, move, capture)) {
            move.promote = true;
            if (evaluate(move, next) == MoveError::None) result.push_back(move);
        }
    }
    return result;
}

MoveError Game::try_play(const Move& move) {
    if (ending_ != Ending::Ongoing) return MoveError::Finished;
    if (!move.from.valid()) return MoveError::Invalid;
    const auto piece = board().at(move.from);
    if (!piece || piece->side != turn()) return MoveError::Invalid;
    const auto candidates = board().moves_from(move.from);
    const Move route{move.from, move.to, move.via};
    if (std::ranges::find(candidates, route) == candidates.end()) return MoveError::Invalid;
    Position next;
    auto error = evaluate(move, next);
    if (error != MoveError::None) return error;
    history_.push_back({position_, move});
    position_ = next;
    adjudicate();
    return MoveError::None;
}

bool Game::standard_start() const {
    const auto& start = history_.empty() ? position_ : history_.front().before;
    return start.turn == Side::Black && start.board == Board::initial();
}

bool Game::play(const Move& move) {
    return try_play(move) == MoveError::None;
}

std::optional<Side> Game::winner() const {
    return winner_;
}

bool Game::resign() {
    if (ending_ != Ending::Ongoing) return false;
    ending_ = Ending::Resignation;
    winner_ = opposite(turn());
    return true;
}

bool Game::agree_draw() {
    if (ending_ != Ending::Ongoing) return false;
    ending_ = Ending::AgreedDraw;
    return true;
}

bool Game::undo() {
    winner_.reset();
    if (ending_ == Ending::AgreedDraw || ending_ == Ending::Resignation) {
        ending_ = Ending::Ongoing;
        return true;
    }
    if (history_.empty()) return false;
    position_ = history_.back().before;
    history_.pop_back();
    ending_ = Ending::Ongoing;
    return true;
}

} // namespace chushogi
