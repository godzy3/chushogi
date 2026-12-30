#pragma once
#include "lan/session.hpp"
#include "thinking.hpp"
#include <algorithm>
#include <utility>

namespace gui {
using namespace chushogi;

enum class Dialog { None, Promote, Stay, New, Resign, Draw, Help, Load, ConfirmLoad, History, Gallery, Computer, Lan, Disconnect, Respond, Lost, Quit };

// Keep a two-step route provisional until every choice has been made.
// No separate GUI rules: all destinations come from Game::moves_from.
struct Match {
    Game game;
    lan::Session net{game};
    std::optional<ai::Opponent> computer;
    Thinking thinking;
    bool computer_offer = false;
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
    bool computer_turn() const {
        return computer && computer->to_move(game);
    }
    bool can_act() const {
        return net.can_act() && !computer_turn() && !computer_offer;
    }
    bool can_undo() const {
        return net.offline() && (computer ? computer->can_undo(game) : has_record());
    }
    void stop_computer() {
        thinking.cancel();
        computer.reset();
        computer_offer=false;
        cancel();
    }
    bool start_computer(Side side, ai::Level level, bool from_here) {
        if (!net.offline() || (from_here && game.ending()!=Ending::Ongoing)) return false;
        if (!from_here) replace(Game{});
        ai::Opponent next{side,level,game.ply()};
        if (computer && computer->side==side) {
            next.start=computer->start;
            next.next_offer=computer->next_offer;
        }
        stop_computer();
        computer=next;
        return true;
    }
    void replace(Game value) {
        if (!net.offline()) return;
        stop_computer();
        animation.reset();
        game = std::move(value);
    }
    void undo() {
        if (!can_undo()) return;
        computer_offer=false;
        thinking.cancel();
        cancel();
        animation.reset();
        if (computer) computer->undo(game);
        else game.undo();
    }
    void animate(const Board& before, Move move) {
        moving = before.at(move.from).value();
        captured={};
        if (move.via) captured[0]=before.at(*move.via);
        if (move.to!=move.from) captured[move.via?1:0]=before.at(move.to);
        animation = move;
        progress = 0;
    }
    // Delay playback while a dialog is open or the previous move is visible.
    bool poll_computer() {
        if (!net.offline() || dialog!=Dialog::None) return true;
        if (computer_offer && !animation) dialog=Dialog::Respond;
        if (!computer_turn()) return true;
        if (!thinking.active()) {
            thinking.start(game,computer->level);
        } else if (!animation && thinking.ready()) {
            const auto move=thinking.take().move;
            const auto before=game.board();
            if (!move || !game.play(*move)) {
                stop_computer();
                return false;
            }
            animate(before,*move);
            computer_offer=computer->offer_after_move(game);
        }
        return true;
    }
    void commit(Move move) {
        if (!can_act()) return;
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
            if (yes && dialog == Dialog::Resign && can_act()) {
                if (net.offline()) game.resign();
                else net.resign();
            }
            if (yes && dialog == Dialog::Draw && can_act()) {
                if (net.playing()) net.offer_draw();
                else if (!computer || computer->accepts_draw(game)) game.agree_draw();
            }
            if (dialog == Dialog::Respond) {
                if (computer_offer) {
                    computer_offer=false;
                    if (yes) game.agree_draw();
                } else net.answer(yes);
            }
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
        if (dialog != Dialog::None || !can_act() || !s.valid()) return false;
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
