#include "panel.hpp"
#include "canvas.hpp"

namespace gui {
void Interface::computer_menu() {
    if (!match.net.offline()) return;
    if (match.computer) {
        human=opposite(match.computer->side);
        level=match.computer->level;
    }
    open(Dialog::Computer);
}

void Interface::start_computer(bool from_here) {
    if (!match.start_computer(opposite(human),level,from_here)) return;
    reverse=human==Side::White;
    notify(reverse?"あなたは後手です":"あなたは先手です");
}

void Interface::computer_panel(const Canvas& box) {
    using enum ai::Level;
    box.text("AI 対局",30,43,30,gold);
    box.text("この PC で思考",470,44,17,subdued,1);
    box.stroke(30,76,470,76,line);
    box.text("あなたの手番",30,111,19,paper);
    if (box.button("先手",30,137,213,45,human==Side::Black)) human=Side::Black;
    if (box.button("後手",257,137,213,45,human==Side::White)) human=Side::White;
    box.text("AI の強さ",30,219,19,paper);
    if (box.button("入門",30,245,104,45,level==Easy)) level=Easy;
    if (box.button("標準",142,245,104,45,level==Normal)) level=Normal;
    if (box.button("じっくり",254,245,104,45,level==Deep)) level=Deep;
    if (box.button("長考",366,245,104,45,level==Long)) level=Long;
    box.text(level==Easy?"一手先の局面で判断します":
             level==Normal?"相手の応手と駒の取り合いを読みます":
             level==Deep?"一手に最長約 3 秒かけて深く読みます":
                         "一手に最長約 15 秒。終盤は最大 13 手先まで",250,322,18,subdued,.5f);
    box.stroke(30,356,470,356,line);
    const bool resume=match.game.ending()==Ending::Ongoing && match.game.ply()!=0;
    if (match.has_record()) box.text("平手で始めると未保存の棋譜が失われます",250,389,17,red,.5f);
    else box.text("平手から開始します。待ったも使えます",250,389,17,subdued,.5f);
    if (box.button("この局面から",30,419,213,49,resume,resume)) start_computer(true);
    if (box.button("平手で開始",257,419,213,49,!resume)) start_computer(false);
    if (match.computer && box.button("二人対局に戻る",30,484,213,44)) {
        match.stop_computer();
        notify("二人対局に戻りました");
    }
    if (box.button("閉じる",match.computer?257.f:143.f,484,213,44)) dismiss();
}
} // namespace gui
