#pragma once
#include "lan/session.hpp"
#include <algorithm>
#include <utility>

namespace gui {
using namespace chushogi;

enum class Dialog { None, Promote, Stay, New, Resign, Draw, Help, Load, ConfirmLoad, History, Gallery, Lan, Disconnect, Respond, Lost, Quit };

// Keep a two-step route provisional until every choice has been made.
// No separate GUI rules: all destinations come from Game::moves_from.
struct Match {
    Game game;
    lan::Session net{game};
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
        if (!net.offline()) return;
        cancel();
        animation.reset();
        game = std::move(value);
    }
    void undo() {
        if (!net.offline()) return;
        cancel();
        animation.reset();
        game.undo();
    }
    void animate(const Board& before, Move move) {
        moving = before.at(move.from).value();
        captured={};
        if (move.via) captured[0]=before.at(*move.via);
        if (move.to!=move.from) captured[move.via?1:0]=before.at(move.to);
        animation = move;
        progress = 0;
    }
    void commit(Move move) {
        const auto before=game.board();
        const auto ply=game.ply();
        if (net.offline()) game.play(move);
        else net.play(move);
        if (game.ply()>ply) animate(before,move);
        cancel();
    }
    void poll() {
        if (!net.playing()) {
            net.poll();
            return;
        }
        const auto before=game.board();
        const auto ply=game.ply();
        net.poll();
        if (game.ply()>ply) animate(before,game.move_at(ply));
    }
    void decide(bool yes) {
        if (dialog == Dialog::Promote) {
            auto move = pending.value();
            move.promote = yes;
            commit(move);
        } else if (dialog == Dialog::Stay && yes) commit(*pending);
        else {
            if (yes && dialog == Dialog::New) replace(Game{});
            if (yes && dialog == Dialog::Resign) {
                if (net.offline()) game.resign();
                else net.resign();
            }
            if (yes && dialog == Dialog::Draw) {
                if (net.offline()) game.agree_draw();
                else net.offer_draw();
            }
            if (dialog == Dialog::Respond) net.answer(yes);
            if ((yes && dialog == Dialog::Disconnect) || dialog == Dialog::Lost || dialog == Dialog::Lan)
                net.close();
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
        if (dialog != Dialog::None || !net.can_act() || !s.valid()) return false;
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
