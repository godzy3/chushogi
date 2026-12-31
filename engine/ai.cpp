#include "chushogi/ai.hpp"

#include <algorithm>
#include <bit>
#include <cstdlib>
#include <iterator>
#include <utility>

namespace chushogi::ai {
using namespace std::chrono_literals;

Limits limits(Level level) {
    switch (level) {
    case Level::Easy: return {1, 0, 250ms};
    case Level::Deep: return {5, 4, 3000ms};
    case Level::Long: return {9, 6, 15s, 13};
    default: return {3, 2, 900ms, 5};
    }
}

bool Opponent::to_move(const Game& game) const {
    return game.ending() == Ending::Ongoing && game.turn() == side;
}

bool Opponent::can_undo(const Game& game) const {
    if (game.ending() == Ending::Resignation || game.ending() == Ending::AgreedDraw) return true;
    return game.ply() >= start + (game.turn() == side ? 1u : 2u);
}

bool Opponent::undo(Game& game) const {
    if (!can_undo(game)) return false;
    game.undo();
    if (game.turn() == side && game.ply() > start) game.undo();
    return true;
}

namespace {
using Clock = std::chrono::steady_clock;
constexpr int win = 1'000'000;
constexpr int infinity = win + 1000;

// Heuristic values in hundredths of a pawn. Royal capture, checkmate and
// material wins are scored separately, using the rules in Game::adjudicate.
constexpr int values[] = {
    100, 135, 250, 310, 365, 330, 360, 515, 510, 280, 365,
    470, 470, 610, 690, 790, 865, 1420, 2050, 540, 2750,
    365, 395, 470, 470, 690, 610, 610, 2050, 1420, 680,
    640, 1030, 1030, 790, 865, 1350, 1430, 2750
};
static_assert(std::size(values) == static_cast<int>(Kind::Count));
int value(Kind kind) { return values[static_cast<int>(kind)]; }
bool royal(Kind k) { return k == Kind::King || k == Kind::Prince; }

struct Evaluation {
    int score;
    bool in_check;
};

// A defending pawn can recapture a queen, but cannot make trading that
// queen for a pawn safe. Consider the cheapest attacker on that square.
int exposure(Kind kind, int defence, std::uint64_t attackers) {
    const int cost = value(kind);
    if (!defence) return cost;
    int cheapest = cost;
    while (attackers) {
        auto attacker = static_cast<Kind>(std::countr_zero(attackers));
        cheapest = std::min(cheapest, value(attacker));
        attackers &= attackers - 1;
    }
    return std::max(cost / 12, cost - cheapest);
}

int distance(Square a, Square b) {
    return std::max(std::abs(a.x - b.x), std::abs(a.y - b.y));
}

constexpr std::uint64_t kind_bit(Kind kind) {
    return std::uint64_t{1} << static_cast<int>(kind);
}

// A lion can eat an adjacent defender and return home. Conversely, a
// distant lion's geometric control does not imply a legal lion capture.
int capture_risk(const Board& board, Square target, Piece victim, int defence,
                 std::uint64_t attackers) {
    using enum Kind;
    constexpr auto lions = kind_bit(Lion) | kind_bit(PromotedKirin);
    constexpr auto twice = lions | kind_bit(HornedFalcon) | kind_bit(SoaringEagle);
    if (!(attackers & twice)) return exposure(victim.kind, defence, attackers);
    // With no visible defender an attacking lion can still uncover a ray
    // behind it. For other undefended pieces any attacker suffices.
    const bool lion_duel = (lions & kind_bit(victim.kind)) && (lions & attackers);
    if (!defence && (!lion_duel || (attackers & ~lions))) return value(victim.kind);

    const Side opponent = opposite(victim.side);
    const int front = opponent == Side::Black ? -1 : 1;
    for (int dy = -1; dy <= 1; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
            Square from{target.x - dx, target.y - dy};
            if (!from.valid() || from == target) continue;
            const auto p = board.at(from);
            if (!p || p->side != opponent) continue;
            if ((lions & kind_bit(p->kind)) ||
                (dy == front && p->kind == (dx == 0 ? HornedFalcon : SoaringEagle)))
                return value(victim.kind);
        }
    }
    if (lion_duel) {
        // Use the rules engine for two-step exceptions (the first victim
        // must be more than a pawn or go-between). This is a static threat.
        Game attack(board, opponent);
        for (int dy = -2; dy <= 2; ++dy) {
            for (int dx = -2; dx <= 2; ++dx) {
                Square from{target.x + dx, target.y + dy};
                if (!from.valid() || distance(from, target) != 2) continue;
                const auto p = board.at(from);
                if (!p || p->side != opponent || !(lions & kind_bit(p->kind))) continue;
                for (const auto& move : attack.moves_from(from, Game::Filter::CapturesOrPromotions))
                    if (move.to == target) return exposure(victim.kind, defence, attackers);
            }
        }
        attackers &= ~lions;
    }
    return attackers ? exposure(victim.kind, defence, attackers) : 0;
}

int king_pressure(Square king, int side, const Board::ControlMap& controls) {
    int pressure = 0;
    for (int dy = -1; dy <= 1; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
            Square s{king.x + dx, king.y + dy};
            if (!s.valid() || s == king) continue;
            const int i = (s.y - 1) * board_size + s.x - 1;
            const int attacks = controls[1 - side][i];
            if (attacks) pressure += 1 + (attacks >= controls[side][i]);
        }
    }
    return pressure * (4 + pressure / 2);
}

// Encourage supported attacks and restrict the last royal's escape routes.
// Use direct controls as a heuristic only. Game still decides check and mate.
struct EndingPieces {
    struct Unit { Square square; Piece piece; };
    std::array<Unit, 16> pieces;
    Square king[2]{};
    int force[2]{};
    int count = 0;

    void add(Square square, Piece p) {
        if (count == int(pieces.size())) return;
        pieces[count++] = {square,p};
        const int side = static_cast<int>(p.side);
        if (royal(p.kind)) king[side] = square;
        else force[side] += value(p.kind);
    }

    int activity(int side, bool to_move, const Board& b, const Board::ControlMap& controls) const {
        const int other = 1 - side;
        const auto us = king[side], them = king[other];
        int exits = 0;
        for (int y = them.y - 1; y <= them.y + 1; ++y) {
            for (int x = them.x - 1; x <= them.x + 1; ++x) {
                Square s{x,y};
                if (!s.valid() || s == them || controls[side][(y-1)*board_size+x-1]) continue;
                const auto occupied = b.at(s);
                if (!occupied || static_cast<int>(occupied->side) == side) ++exits;
            }
        }
        const bool ahead = force[side] > force[other] + 75;
        int score = (8 - exits) * (ahead ? 14 : 7) + std::max(0, 3 - exits) * 22;
        // The king needs to join the attack even if the promotion zone is far away.
        if (ahead) score += 8 * (board_size - distance(us,them));
        int nearest = board_size;
        for (int i = 0; i < count; ++i) {
            const auto [s,p] = pieces[i];
            if (royal(p.kind)) continue;
            if (static_cast<int>(p.side) != side) {
                nearest = std::min(nearest, distance(us,s));
                continue;
            }
            // Keep a route back to our king. Losing the last escort can end
            // the game immediately, even with our own king out of check.
            const int separation = distance(us,s);
            const int danger = distance(s,them);
            score += 7 * (board_size - separation) + (separation == 1 ? 24 : 0);
            score += (ahead ? 9 : 4) * (board_size - danger);
            // The opposing king can herd an unguarded short-range piece
            // into a corner. Count safe exits before it gets trapped.
            if (danger <= 3 && separation > 1 && value(p.kind) <= 400 &&
                !controls[side][(s.y-1)*board_size+s.x-1]) {
                int safe = 0;
                for (const Move& m : b.moves_from(s)) {
                    if (!controls[other][(m.to.y-1)*board_size+m.to.x-1] && ++safe == 4) break;
                }
                score -= (4 - danger) * (12 + (4 - safe) * 12);
            }
            if (p.kind == Kind::Pawn || p.kind == Kind::GoBetween) {
                const int step = side == 0 ? -1 : 1;
                const int rank = side == 0 ? s.y : board_size + 1 - s.y;
                const Square next{s.x,s.y+step};
                if (rank > 4 && !b.at(next) && !controls[other][(next.y-1)*board_size+next.x-1]) {
                    const int steps = rank - 4;
                    score += 80 / steps;
                    // Against a bare king, count the recapture after promotion
                    // as well as an extra tempo if the defender moves first.
                    const Square promotion{s.x, s.y + steps * step};
                    const int replies = steps + (to_move ? 0 : 1);
                    if (count == 3 && distance(them, promotion) > replies) {
                        bool clear = true;
                        for (int n = 2; n <= steps; ++n)
                            if (b.at({s.x, s.y + n * step})) clear = false;
                        if (clear) score += value(*promotion_of(p.kind)) - value(p.kind);
                    }
                }
            }
        }
        return score - 16 * nearest;
    }
};

Evaluation evaluate(const Game& game) {
    const Board& board = game.board();
    Board::Attackers attackers;
    const auto controls = board.control_map(&attackers);
    int scores[2]{}, royals[2]{}, worst[2]{};
    int live = 0, endgame[2]{}, royal_risk[2]{};
    Square king[2]{};
    EndingPieces ending;
    bool attacked[2]{};
    const int us = static_cast<int>(game.turn());
    for (int y = 1; y <= board_size; ++y) {
        for (int x = 1; x <= board_size; ++x) {
            const auto index = (y - 1) * board_size + x - 1;
            const int center = std::min(x - 1, board_size - x) + std::min(y - 1, board_size - y);
            for (int side : {0,1}) {
                auto count = controls[side][index];
                if (count) scores[side] += 2 + center / 3 + std::min(count, 3);
            }
            const auto p = board.at({x,y});
            if (!p) continue;
            const int side = static_cast<int>(p->side);
            const int defence = controls[side][index];
            const int threat = controls[1 - side][index];
            const int advance = side == 0 ? board_size - y : y - 1;
            const auto kind = p->kind;
            if ((kind == Kind::Pawn || kind == Kind::Lance) && advance == board_size - 1) continue;
            ++live;
            ending.add({x,y},*p);
            int score = value(kind);
            if (royal(kind)) {
                ++royals[side];
                king[side] = {x,y};
                attacked[side] |= threat > 0;
                score += std::min(3, defence) * 15 - advance * 5;
                // With few pieces left the king needs to support the advance.
                endgame[side] += 6 * center + advance * 5;
            } else {
                score += center * (kind == Kind::Lion || kind == Kind::PromotedKirin ? 6 : 2);
                if (auto promoted = promotion_of(kind)) {
                    score += advance * (kind == Kind::Pawn ? 6 : 3);
                    // Reward progress towards the promotion zone. Smaller
                    // bonuses for pieces that have little to gain by promoting.
                    const int gain = value(*promoted) - value(kind);
                    endgame[side] += std::min(advance, 7) * std::clamp(gain / 35, 2, 14);
                }
            }
            if (threat) {
                // A fork is valuable, but most moves cannot cash in every threat at once.
                const int risk = capture_risk(board, {x,y}, *p, defence, attackers[1 - side][index]);
                score -= risk / 10;
                if (royal(kind)) royal_risk[side] = std::max(royal_risk[side], risk);
                else worst[side] = std::max(worst[side], risk);
            }
            scores[side] += score;
        }
    }
    const int them = 1 - us;
    const bool check = royals[us] == 1 && attacked[us];
    // Ignoring check is allowed in Chu Shogi. Losing the last royal next turn
    // must outweigh even a large material gain, including at the search horizon.
    if (royals[them] == 1 && attacked[them]) return {win / 2, check};
    const bool sparse = live < 16 && royals[0] == 1 && royals[1] == 1;
    for (int s : {0,1}) {
        if (sparse) {
            // Do not count an escapable check as a hanging piece.
            scores[s] += royal_risk[s] / 10;
            endgame[s] += ending.activity(s, s == us, board, controls);
        } else {
            worst[s] = std::max(worst[s], royal_risk[s]);
            if (royals[s] == 1) scores[s] -= king_pressure(king[s], s, controls);
        }
    }
    // Fade in endgame terms to avoid a sharp jump after a capture.
    for (int s : {0,1}) scores[s] += endgame[s] * std::clamp(16 - live, 0, 10) / 10;
    scores[them] -= worst[them] * 4 / 5;
    scores[us] -= worst[us] / 8;
    // A check with an escape is tempo, not the loss of a royal.
    return {scores[us] - scores[them] - (check ? (sparse ? 40 : 100) : 0), check};
}

// Draw offers are a playing preference, never an adjudication rule.
// An offer accompanies the computer's move, so it is the human's turn
// for both kinds of decision. Never interrupt a check or a finished game.
enum class DrawPolicy { Continue, Accept, Propose };

bool quiet(const Game& game, std::size_t plies) {
    if (game.ply() < plies) return false;
    for (auto i = game.ply() - plies; i < game.ply(); ++i) {
        const auto& before = game.board_before(i);
        const auto move = game.move_at(i);
        const auto kind = before.at(move.from)->kind;
        if (move.promote || kind == Kind::Pawn || kind == Kind::Lance ||
            (move.via && before.at(*move.via)) || (move.from != move.to && before.at(move.to)))
            return false;
    }
    return true;
}

DrawPolicy draw_policy(const Game& game, Side computer) {
    if (game.ending() != Ending::Ongoing || game.turn() == computer) return DrawPolicy::Continue;
    const auto& b = game.board();
    const auto controls = b.control_map();
    int material[2]{}, royals[2]{};
    bool contact = false;
    for (int y = 1; y <= board_size; ++y) {
        for (int x = 1; x <= board_size; ++x) {
            auto p = b.at({x,y});
            if (!p) continue;
            const int side = static_cast<int>(p->side);
            const auto rank = p->side == Side::Black ? y : board_size + 1 - y;
            if (rank == 1 && (p->kind == Kind::Pawn || p->kind == Kind::Lance)) continue;
            const bool hit = controls[1 - side][(y - 1)*board_size + x - 1] != 0;
            if (royal(p->kind)) {
                if (hit) return DrawPolicy::Continue;
                ++royals[side];
            }
            contact |= hit;
            material[side] += value(p->kind);
        }
    }
    if (!royals[0] || !royals[1]) return DrawPolicy::Continue;
    const int side = static_cast<int>(computer);
    const int lead = material[side] - material[1 - side];
    // Take a draw offered by the opponent when behind by at least a bishop.
    // Do not ask the human for a draw just because the computer is losing.
    if (lead <= -value(Kind::Bishop)) return DrawPolicy::Accept;
    if (contact || std::abs(lead) > value(Kind::Pawn) ||
        std::max(material[0], material[1]) > value(Kind::King) + 2 * value(Kind::Gold) ||
        !quiet(game, 12)) return DrawPolicy::Continue;
    return DrawPolicy::Propose;
}

// Prefer a fresh continuation over shuffling back and forth when their
// evaluations are close. This is a root preference, not a repetition rule.
int return_penalty(const Game& game, bool sparse) {
    const auto ply = game.ply();
    if (game.ending() != Ending::Ongoing || ply < 2) return 0;
    const auto last = game.move_at(ply - 1);
    const auto& before = game.board_before(ply - 1);
    if (last.promote || (last.via && before.at(*last.via)) ||
        (last.to != last.from && before.at(last.to))) return 0;
    int cost = 0;
    if (sparse && ply >= 3 && !last.via) {
        const auto prior = game.move_at(ply - 3);
        if (last.to == prior.from && last.from == prior.to) cost = 14;
    }
    const std::size_t window = sparse ? 32 : 16;
    for (std::size_t back = 2; back <= window && back <= ply; back += 2) {
        if (game.board_before(ply - back) == game.board()) cost += sparse ? 45 : 35;
        if (sparse && back <= 12 && back < ply && game.move_at(ply - 1 - back).to == last.to)
            cost += 8;
    }
    return cost;
}

struct Candidate {
    Move move;
    int priority;
    bool quiet;
};

// Only cache information that can be shared between different move histories.
// The hint is matched against legal moves. Search scores can depend on the
// repetition history and the one-turn ban on counter-capturing a lion.
struct Entry {
    std::uint64_t key = 0;
    std::optional<Evaluation> evaluation;
    std::optional<Move> hint;
};

std::uint64_t position_key(const Game& game) {
    // Keep the turn outside the bits used by the first square/piece pair.
    std::uint64_t key = (1ULL + static_cast<int>(game.turn())) << 32;
    for (int y = 1; y <= board_size; ++y) {
        for (int x = 1; x <= board_size; ++x) {
            if (auto p = game.board().at({x,y})) {
                const auto square = (y - 1) * board_size + x - 1;
                const int id = square * 128 + static_cast<int>(p->side) * 64 + static_cast<int>(p->kind);
                key = (key ^ (id + 1)) * 0x9e3779b97f4a7c15ULL;
                key ^= key >> 32;
            }
        }
    }
    return key;
}

class Search {
public:
    Search(Limits limits, std::stop_token stop)
        : limits_(limits), stop_(stop), deadline_(Clock::now() + limits.time) {}

    Result run(Game& game) {
        Result best;
        if (game.ending() != Ending::Ongoing || stop_.stop_requested()) return best;
        auto roots = generate(game, false, 0, {});
        if (roots.empty() || stop_.stop_requested()) return best;
        best.move = roots.front().move;
        int count = 0;
        for (int y = 1; y <= board_size; ++y)
            for (int x = 1; x <= board_size; ++x)
                count += game.board().at({x,y}).has_value();
        const int cap = count <= 8 ? std::max(limits_.depth, limits_.endgame_depth) : limits_.depth;
        if (cap > 1 && !expired()) table_.resize(cap >= 7 ? 262144 : 32768);
        const bool checked = game.in_check();
        for (int depth = 1; depth <= cap && !expired(); ++depth) {
            int alpha = -infinity;
            auto chosen = roots.begin();
            for (auto it = roots.begin(); it != roots.end(); ++it) {
                if (expired()) break;
                if (!game.play(it->move)) continue;
                // Always get a quick one-ply answer before extending exchanges.
                const bool reduce = depth >= 4 && it - roots.begin() >= 10 && it->quiet && !checked;
                int score = child_score(game, depth - 1, depth == 1 ? 0 : limits_.exchanges,
                                        alpha, infinity, 1, it == roots.begin(), reduce);
                if (score > alpha && std::abs(score) < win / 2) score -= return_penalty(game, count < 16);
                game.undo();
                if (aborted_) break;
                if (score > alpha) {
                    alpha = score;
                    chosen = it;
                }
                if (alpha == win - 1) break;
            }
            if (aborted_) break;
            best.move = chosen->move;
            best.depth = depth;
            std::rotate(roots.begin(), chosen, chosen + 1);
            if (alpha >= win - depth) break;
        }
        best.nodes = nodes_;
        return stop_.stop_requested() ? Result{} : best;
    }

private:
    Limits limits_;
    std::stop_token stop_;
    Clock::time_point deadline_;
    bool aborted_ = false;
    std::uint64_t nodes_ = 0;
    // Try a quiet refutation early in sibling positions at the same depth.
    // Ordering only: repetition and lion restrictions still apply on every path.
    std::array<std::optional<Move>, 24> refutations_{};
    std::vector<Entry> table_;
    using History = std::array<std::array<int, board_size * board_size>, static_cast<int>(Kind::Count)>;
    History history_[2]{};

    int& history(Piece piece, Square to) {
        return history_[static_cast<int>(piece.side)][static_cast<int>(piece.kind)]
                       [(to.y - 1) * board_size + to.x - 1];
    }

    bool expired() {
        if (stop_.stop_requested() || Clock::now() >= deadline_) aborted_ = true;
        return aborted_;
    }

    std::vector<Candidate> generate(const Game& game, bool tactical, int distance,
                                    const std::optional<Move>& hint) {
        std::vector<Candidate> moves;
        moves.reserve(tactical ? 12 : 96);
        bool pass = false;
        const auto& board = game.board();
        const auto filter = tactical ? Game::Filter::CapturesOrPromotions : Game::Filter::All;
        auto gain = [&](Square s) {
            const auto p = board.at(s);
            return !p ? 0 : royal(p->kind) ? 10000 : value(p->kind);
        };
        for (int y = 1; y <= board_size; ++y) {
            if (stop_.stop_requested()) break;
            for (int x = 1; x <= board_size; ++x) {
                const Square from{x,y};
                const auto piece = board.at(from);
                if (!piece || piece->side != game.turn()) continue;
                const int cost = value(piece->kind);
                for (const auto& move : game.moves_from(from, filter)) {
                    const int capture = (move.via ? gain(*move.via) : 0)
                                      + (move.to != from ? gain(move.to) : 0);
                    const bool stay = move.to == from && !capture;
                    if (stay && std::exchange(pass, true)) continue;
                    const int bonus = move.promote ? value(*promotion_of(piece->kind)) - cost : 0;
                    const bool quiet = !capture && !move.promote;
                    int priority = 16 * (capture + bonus) - (capture ? cost : 0);
                    if (quiet) {
                        priority = stay ? -1 : history(*piece, move.to);
                        if (distance < int(refutations_.size()) && refutations_[distance] == move)
                            priority = 900;
                    }
                    if (hint == move) priority = infinity;
                    moves.push_back({move, priority, quiet});
                }
            }
        }
        std::stable_sort(moves.begin(), moves.end(), [](const Candidate& a, const Candidate& b) {
            return a.priority > b.priority;
        });
        return moves;
    }

    // Search the principal variation with a full window. A late, quiet
    // alternative must beat alpha again at full depth before we trust it.
    int child_score(Game& game, int depth, int exchanges, int alpha, int beta,
                    int ply, bool first, bool reduce) {
        if (!first) {
            if (reduce && !game.in_check()) {
                int score = -negamax(game, depth - 1, exchanges, -alpha - 1, -alpha, ply);
                if (aborted_ || score <= alpha) return score;
            }
            int score = -negamax(game, depth, exchanges, -alpha - 1, -alpha, ply);
            if (aborted_ || score <= alpha || score >= beta) return score;
        }
        return -negamax(game, depth, exchanges, -beta, -alpha, ply);
    }

    int negamax(Game& game, int depth, int exchanges, int alpha, int beta, int distance) {
        ++nodes_;
        if (expired()) return 0;
        if (game.ending() != Ending::Ongoing) {
            if (!game.winner()) return 0;
            return game.winner() == game.turn() ? win - distance : distance - win;
        }
        if (table_.empty()) return evaluate(game).score;
        const auto key = position_key(game);
        auto& entry = table_[key % table_.size()];
        if (entry.key != key) entry = Entry{key, {}, {}};
        int best = -infinity;
        bool tactical = false;
        if (!depth) {
            if (!entry.evaluation) entry.evaluation = evaluate(game);
            const auto eval = *entry.evaluation;
            if (!exchanges) return eval.score;
            // Search captures and promotions past the horizon. In check, also
            // consider quiet escapes and creating a second royal.
            tactical = !eval.in_check;
            if (tactical) {
                best = eval.score;
                if (best >= beta) return best;
                alpha = std::max(alpha, best);
            }
        }
        const bool can_reduce = depth >= 3 && !game.in_check();
        int tried = 0;
        std::optional<Move> best_move;
        for (auto candidate : generate(game, tactical, distance, entry.hint)) {
            if (expired()) return 0;
            if (!game.play(candidate.move)) continue;
            const bool reduce = can_reduce && candidate.quiet && tried >= 5;
            const int score = depth
                ? child_score(game, depth - 1, exchanges, alpha, beta, distance + 1, tried == 0, reduce)
                : -negamax(game, 0, exchanges - 1, -beta, -alpha, distance + 1);
            game.undo();
            if (aborted_) return 0;
            ++tried;
            if (score > best) {
                best = score;
                best_move = candidate.move;
            }
            alpha = std::max(alpha, best);
            if (alpha >= beta) {
                if (candidate.quiet && depth && distance < int(refutations_.size())) {
                    refutations_[distance] = candidate.move;
                    int& merit = history(*game.board().at(candidate.move.from), candidate.move.to);
                    merit += depth * depth * (800 - merit) / 256;
                }
                break;
            }
        }
        if (best_move && depth) {
            if (entry.key != key) entry = Entry{key, {}, {}};
            entry.hint = best_move;
        }
        return best == -infinity ? evaluate(game).score : best;
    }
};
} // namespace

bool Opponent::accepts_draw(const Game& game) const {
    return draw_policy(game, side) != DrawPolicy::Continue;
}

bool Opponent::offer_after_move(const Game& game) {
    if (game.ply() < next_offer || game.ply() <= start ||
        draw_policy(game, side) != DrawPolicy::Propose) return false;
    next_offer = game.ply() + 24;
    return true;
}

Result search(Game game, Limits limits, std::stop_token stop) {
    return Search(limits, stop).run(game);
}
} // namespace chushogi::ai
