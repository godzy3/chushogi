#pragma once
#include "chushogi/board.hpp"
#include <algorithm>
#include <utility>

namespace gui {
using namespace chushogi;

enum class Dialog { None, Promote, Stay, New, Resign, Draw, Help, Load, ConfirmLoad, History, Gallery, Quit };

// Keep a two-step route provisional until every choice has been made.
// No separate GUI rules: all destinations come from Game::moves_from.
struct Match {
    Game game;
    Dialog dialog = Dialog::None;
    std::optional<Square> selected, via;
    std::vector<Move> choices;
    std::optional<Move> pending;
    std::optional<Move> animation;
    Piece moving{};
    // The engine commits immediately. Retain both victims for visual playback only.
    std::array<std::optional<Piece>,2> captured{};
    float progress = 1;

    bool has_record() const {
        return game.ply() != 0 || game.ending() != Ending::Ongoing;
    }
    void cancel() {
        selected.reset();
        via.reset();
        pending.reset();
        choices.clear();
        dialog = Dialog::None;
    }
    void replace(Game value) {
        cancel();
        animation.reset();
        game = std::move(value);
    }
    void undo() {
        cancel();
        animation.reset();
        game.undo();
    }
    void commit(Move move) {
        moving = game.board().at(move.from).value();
        captured={};
        if (move.via) captured[0]=game.board().at(*move.via);
        if (move.to!=move.from) captured[move.via?1:0]=game.board().at(move.to);
        if (game.play(move)) {
            animation = move;
            progress = 0;
        }
        cancel();
    }
    void decide(bool yes) {
        if (dialog == Dialog::Promote) {
            auto move = pending.value();
            move.promote = yes;
            commit(move);
        } else if (dialog == Dialog::Stay && yes) commit(*pending);
        else {
            if (yes && dialog == Dialog::New) replace(Game{});
            if (yes && dialog == Dialog::Resign) game.resign();
            if (yes && dialog == Dialog::Draw) game.agree_draw();
            cancel();
        }
    }
    bool can_continue(Square s) const {
        return std::ranges::any_of(choices,[&](auto m) {return m.via == s;});
    }
    std::optional<Move> destination(Square s) const {
        for (auto m : choices) {
            if (!via && !m.via && m.to == s) return m;
            if (via && ((m.via == via && m.to == s) ||
                        (s == via && !m.via && m.to == s))) return m;
        }
        return {};
    }
    bool click(Square s) {
        if (dialog != Dialog::None || game.ending() != Ending::Ongoing || !s.valid()) return false;
        if (selected) {
            if (!via && s == selected) {
                for (auto m : choices) {
                    if (m.to == s && m.via && !game.board().at(*m.via)) {
                        pending = m;
                        dialog = Dialog::Stay;
                        return true;
                    }
                }
                cancel();
                return true;
            }
            if (!via && can_continue(s) && game.board().at(s)) {
                via = s;
                return true;
            }
            if (auto move = destination(s)) {
                auto promoted = *move;
                promoted.promote = true;
                if (!move->promote && std::ranges::find(choices,promoted) != choices.end()) {
                    pending = *move;
                    dialog = Dialog::Promote;
                } else commit(*move);
                return true;
            }
        }
        auto p = game.board().at(s);
        if (p && p->side == game.turn()) {
            cancel();
            selected = s;
            choices = game.moves_from(s);
            return true;
        }
        return false;
    }
};
} // namespace gui
