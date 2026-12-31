#include "panel.hpp"
#include "canvas.hpp"
#include <charconv>

namespace gui {
namespace {
const char* problem(lan::Error error) {
    using enum lan::Error;
    switch (error) {
    case Login: return "EOS にログインできません。設定を確認してください";
    case Relay: return "中継を利用できないため接続を中止しました";
    case SelfInvite: return "自分の招待です。別の PC から参加してください";
    case Expired: return "招待の期限が切れました。作成し直してください";
    case Mismatch: return "両者で同じ未終局の棋譜を開いてください";
    case Address: return "LAN 内の IPv4 アドレスを確認してください";
    case Bind: return "待ち受けできません。IP とポートを確認してください";
    case Connect: return "ホストに接続できませんでした";
    case Cancelled: return "相手が接続を取り消しました";
    case Timeout: return "相手からの応答がありません";
    case Disconnected: return "相手との接続が切れました";
    case Protocol: return "通信内容が不正です。両者の版を確認してください";
    default: return "";
    }
}
} // namespace

std::uint16_t LanForm::number() const {
    std::uint16_t n=0;
    const auto end=port.data()+port.size();
    auto result=std::from_chars(port.data(),end,n);
    return result.ec==std::errc{} && result.ptr==end ? n : 0;
}

void LanForm::input() {
    if (join && IsKeyPressed(KEY_TAB)) edit_port=!edit_port;
    auto& field=edit_port ? port : ip;
    if (!edit_port && !join) return;
    if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && !field.empty())
        field.pop_back();
    if (IsKeyPressed(KEY_DELETE)) field.clear();
    for (int ch=GetCharPressed();ch>0;ch=GetCharPressed()) {
        if (field.size()>=(edit_port?5u:15u)) continue;
        if ((ch>='0' && ch<='9') || (!edit_port && ch=='.')) field.push_back(char(ch));
    }
}

void Interface::network_menu(bool internet) {
    if (match.computer) {
        notify("AI 設定で二人対局に戻してください");
        return;
    }
    if (match.net.playing()) {
        open(Dialog::Disconnect);
    } else if (match.net.offline()) {
        form.internet=internet;
        form.invite.reset();
        form.message.clear();
        form.resume=false;
        form.join=false;
        match.net.close();
        if (internet) form.setup=online::setup(folder);
        else form.addresses=lan::local_interfaces();
        form.adapter=0;
        form.edit_port=false;
        open(Dialog::Lan);
    }
}

void Interface::connected() {
    open(Dialog::None);
    match.animation.reset();
    reverse=match.net.side()==Side::White;
    notify(reverse?"対局開始　あなたは後手です":"対局開始　あなたは先手です");
}

void Interface::network_tick() {
    auto& net=match.net;
    if (net.offline()) return;
    const auto was_playing=net.playing(), offered=net.offered();
    const auto state=net.state();
    match.poll();
    // A click on the waiting screen must not approve an incoming request.
    if (net.state()==lan::State::Approval && state!=net.state()) accept_after=GetTime()+.3;
    if (state!=net.state() && net.internet()) {
        form.invite.reset();
        form.message.clear();
        if (net.state()==lan::State::Lost && match.has_record()) save();
    }
    if (net.state()==lan::State::Lost) {
        if (match.dialog!=Dialog::Lost && match.dialog!=Dialog::Quit) open(Dialog::Lost);
    } else if (net.playing()) {
        if (!was_playing) connected();
        if (net.needs_answer() && match.dialog!=Dialog::Respond && match.dialog!=Dialog::Quit) {
            accept_after=GetTime()+.3;
            open(Dialog::Respond);
        }
        if (offered && !net.offered() && match.game.ending()==Ending::Ongoing)
            notify("持将棋は不成立です");
    }
}

void Interface::dismiss() {
    auto d=match.dialog;
    if (d==Dialog::Lan) form.invite.reset();
    if (d==Dialog::Lan || d==Dialog::Respond || d==Dialog::Lost) match.decide(false);
    open(Dialog::None);
}

void Interface::online_panel(const Canvas& box) {
    auto& net=match.net;
    auto& f=form;
    const auto state=net.state();
    box.text("ネット対局",30,43,28,gold);
    box.text("EOS   /   中継のみ",470,44,17,subdued,1);
    box.stroke(30,76,470,76,line);
    if (net.offline()) {
        if (f.setup!=online::Setup::Available) {
            const bool sdk=f.setup==online::Setup::NoSdk;
            box.text(sdk?"EOS 非対応のビルドです":"EOS の設定が必要です",250,151,26,paper,.5f);
            box.text(sdk?"EOS SDK を組み込んだ版をご利用ください":"chushogi-eos.ini を確認してください",250,215,19,subdued,.5f);
            box.text("詳しくは README のネット対局をご覧ください",250,255,18,subdued,.5f);
            box.text("LAN 対局は設定なしで使えます",250,313,18,gold,.5f);
            if (box.button("閉じる",144,388,212,50)) dismiss();
            return;
        }
        auto tab=[&](const char* label,float x,bool join) {
            if (box.button(label,x,98,213,46,join==f.join) && join!=f.join) {
                net.close();
                f.join=join;
                f.invite.reset();
                f.message.clear();
            }
        };
        tab("招待する  /  先手",30,false);
        tab("参加する  /  後手",257,true);
        const bool can_resume=match.game.ply() && match.game.ending()==Ending::Ongoing;
        if (f.join) {
            if (box.button("招待を貼り付ける",30,173,212,46)) {
                net.close();
                const char* raw=GetClipboardText();
                f.invite=online::Invite::parse(raw?raw:"");
                f.message=f.invite?"":"招待の形式を確認してください";
            }
            box.text(!f.invite?"未入力":f.invite->resume?"再開の招待":"平手の招待",354,196,20,gold,.5f);
        } else {
            if (box.button("平手で開始",30,173,213,46,!f.resume)) f.resume=false;
            if (box.button("この棋譜で再開",257,173,213,46,f.resume,can_resume)) f.resume=true;
        }
        const bool resume=f.join?(f.invite && f.invite->resume):f.resume;
        box.text(resume?"双方で同じ棋譜を開いてから接続します":
                 f.join?"招待は相手から直接受け取ってください":"招待は 1 人用で、10 分間有効です",250,252,18,paper,.5f);
        box.text("EOS で端末を認証します。Epic アカウントは不要です",250,296,16,subdued,.5f);
        const auto warning=net.error()!=lan::Error::None?problem(net.error()):
            !f.message.empty()?f.message.c_str():resume && !can_resume?"先に対局中の棋譜を開いてください":
            !resume && match.has_record()?"開始時に未保存の棋譜が失われます":"";
        box.text(warning,250,343,17,red,.5f);
        if (box.button("閉じる",30,388,190,50)) dismiss();
        if (box.button(f.join?"参加する":"招待を作る",234,388,236,50,true,
                       (!f.join || f.invite.has_value()) && (!resume || can_resume))) {
            net.start_online(online::login(folder),f.invite,resume);
            f.invite.reset();
            f.message.clear();
        }
        return;
    }
    const auto& link=*net.internet();
    box.text(link.resume()?"棋譜から再開":"平手",250,117,20,subdued,.5f);
    if (state==lan::State::Listening) {
        box.text("参加者を待っています",250,169,26,paper,.5f);
        if (box.button("招待をコピー",134,211,232,48,true)) {
            auto invite=link.invitation();
            if (!invite.empty()) {
                SetClipboardText(invite.c_str());
                f.message="コピーしました";
            }
        }
        box.text(f.message.empty()?"対局相手にだけ送ってください":f.message,250,294,19,gold,.5f);
        box.text("残り "+std::to_string(link.remaining())+" 秒",250,339,18,subdued,.5f);
    } else if (state==lan::State::Approval || state==lan::State::Waiting) {
        const bool host=state==lan::State::Approval;
        box.text(host?"この相手と対局しますか？":"ホストの承認を待っています",250,169,25,paper,.5f);
        box.text("確認番号",250,223,17,subdued,.5f);
        box.text(link.verification(),250,267,32,gold,.5f,4);
        box.text(host?"相手と番号を照合してから承認してください":"この番号をホストに伝えてください",250,333,18,paper,.5f);
        if (host) {
            if (box.button("拒否",30,388,190,50)) dismiss();
            if (box.button("承認して開始",234,388,236,50,true) && net.approve()) connected();
            return;
        }
    } else {
        box.text(state==lan::State::SigningIn?"EOS に接続しています":"相手に接続しています",250,215,26,paper,.5f);
        box.text("直接接続は使用しません",250,275,18,subdued,.5f);
    }
    if (box.button("取り消す",144,388,212,50)) net.close();
}

void Interface::network_panel(const Canvas& box) {
    auto& net=match.net;
    auto& f=form;
    const auto state=net.state();
    const bool choosing=net.offline();
    const bool approval=state==lan::State::Approval;
    box.text("LAN 対局",30,43,29,gold);
    box.text("平手 ・ 二人対局",470,44,17,subdued,1);
    box.stroke(30,76,470,76,line);
    if (choosing) {
        if (box.button("ホスト  /  先手",30,98,213,46,!f.join) && f.join) {
            f.join=false;
            f.edit_port=false;
            net.close();
        }
        if (box.button("参加  /  後手",257,98,213,46,f.join) && !f.join) {
            f.join=true;
            f.edit_port=false;
            net.close();
        }
        auto field=[&](float x,float y,float w,const std::string& value,bool port) {
            auto rect=box.rect(x,y,w,45);
            if (box.hot(rect) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) f.edit_port=port;
            const bool focus=f.edit_port==port;
            DrawRectangleRounded(rect,.14f,6,raised);
            DrawRectangleRoundedLinesEx(rect,.14f,6,box.k,focus?gold:line);
            box.text(value+(focus && std::fmod(GetTime(),1.)<.55?"|":""),x+14,y+22,23);
        };
        box.text(f.join?"ホストの IP":"自分の IP",30,196,19,subdued);
        if (f.join) {
            field(165,173,305,f.ip,false);
        } else {
            const auto n=f.addresses.size();
            if (box.button("<",165,173,46,45,false,n>1)) f.adapter=(f.adapter+n-1)%n;
            if (box.button(">",424,173,46,45,false,n>1)) f.adapter=(f.adapter+1)%n;
            box.text(f.addresses.at(f.adapter),317,195,22,paper,.5f);
        }
        box.text("ポート",30,257,19,subdued);
        field(165,234,128,f.port,true);
        box.text("TCP    1 - 65535",315,257,17,subdued);
        auto hint=f.join?"ホストの IP とポートを入力してください":
            f.addresses[f.adapter]=="127.0.0.1"?"この IP は同じ PC での対局専用です":"この IP とポートを相手に伝えてください";
        if (net.error()!=lan::Error::None) box.text(problem(net.error()),250,310,17,red,.5f);
        else box.text(hint,250,310,17,subdued,.5f);
    } else {
        const bool host=net.side()==Side::Black;
        box.text(host?"ホスト  /  先手":"参加  /  後手",250,118,20,gold,.5f);
        box.text(approval?"この相手と対局しますか？":
                 state==lan::State::Listening?"参加者を待っています":
                 state==lan::State::Waiting?"ホストの承認を待っています":"接続しています",250,176,27,paper,.5f);
        auto endpoint=approval ? "参加者   "+net.peer() :
            (host?f.addresses.at(f.adapter):f.ip)+"  :  "+std::to_string(net.port());
        box.text(endpoint,250,233,25,gold,.5f);
        box.text(approval?"相手の IP を確認してから開始してください":
                 host?"この IP とポートを相手に伝えてください":"承認されると後手で対局を開始します",250,299,18,subdued,.5f);
    }
    box.text(match.has_record()?"開始時に未保存の棋譜が失われます":"信頼できる LAN 内でご利用ください",250,348,17,
             match.has_record()?red:subdued,.5f);
    if (choosing || approval) {
        if (box.button(approval?"拒否":"閉じる",30,388,190,50)) dismiss();
        const auto port=f.number();
        const bool valid=port && (!f.join || lan::local_address(f.ip));
        if (box.button(approval?"承認して開始":f.join?"参加する":"待ち受ける",234,388,236,50,true,approval || valid)) {
            if (approval) {
                if (net.approve()) connected();
            } else net.start(!f.join,f.join?f.ip:f.addresses.at(f.adapter),port);
        }
    } else if (box.button("取り消す",144,388,212,50)) net.close();
}
} // namespace gui
