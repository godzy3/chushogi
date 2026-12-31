#include "match.hpp"
#include "chushogi/record.hpp"
#include <deque>
#include <iostream>
#include <stdexcept>

using namespace chushogi;
using namespace std::chrono_literals;
using online::Event;
using online::Invite;
using online::Link;
using lan::State;
using lan::Error;
#define CHECK(...) do { if (!(__VA_ARGS__)) throw std::runtime_error( \
    std::string("line ") + std::to_string(__LINE__) + ": " #__VA_ARGS__); } while (false)

namespace {
const std::string host(32,'a'),guest(32,'b'),stranger(32,'c');

// Replace only the EOS endpoint. Messages still pass through the production
// invite filter, protocol, game and UI match controller in both directions.
struct Bus {
    std::deque<Event> events[2];
    std::string socket;
    int accepted=0;
};
struct Mock : online::Endpoint {
    Bus& bus;
    int side;
    Mock(Bus& bus,int side):bus(bus),side(side) {}
    Event poll() override {
        auto& q=bus.events[side];
        if (q.empty()) return {};
        auto event=q.front(); q.pop_front(); return event;
    }
    bool bind(const std::string& name,bool hosting) override {
        CHECK(hosting==(side==0) && name.size()==32);
        if (hosting) bus.socket=name;
        else CHECK(name==bus.socket);
        return true;
    }
    bool accept(const std::string& user,const std::string& name) override {
        if (side==1) {
            CHECK(user==host);
            CHECK(name==bus.socket);
            bus.events[0].push_back({Event::Request,guest,name});
        } else {
            CHECK(user==guest && name==bus.socket);
            ++bus.accepted;
            bus.events[0].push_back({Event::Connected,guest,name});
            bus.events[1].push_back({Event::Connected,host,name});
        }
        return true;
    }
    bool send(std::string_view data) override {
        bus.events[1-side].push_back({Event::Message,side?guest:host,bus.socket,std::string(data)});
        return true;
    }
};

struct Pair {
    Bus bus;
    gui::Match h,c;
    void tick() { for (int i=0;i<16;++i) { h.poll(); c.poll(); } }
    Invite invite(bool resume=false) {
        bus.events[0].push_back({Event::Ready,host});
        CHECK(h.net.start_online(std::make_unique<Mock>(bus,0),{},resume));
        CHECK(!h.can_act() && h.net.state()==State::SigningIn);
        h.poll();
        CHECK(h.net.state()==State::Listening);
        auto text=h.net.internet()->invitation();
        auto i=Invite::parse(text);
        CHECK(i && i->host==host && i->resume==resume && i->text()==text);
        return *i;
    }
    void join(Invite i) {
        bus.events[1].push_back({Event::Ready,guest});
        CHECK(c.net.start_online(std::make_unique<Mock>(bus,1),i));
        tick();
    }
    void play(bool resume=false) {
        const int previous=bus.accepted;
        auto i=invite(resume);
        bus.events[0].push_back({Event::Request,stranger,std::string(32,'1')});
        h.poll();
        CHECK(bus.accepted==previous && h.net.state()==State::Listening);
        join(i);
        CHECK(bus.accepted==previous+1 && h.net.state()==State::Approval && c.net.state()==State::Waiting);
        CHECK(h.net.internet()->invitation().empty());
        CHECK(h.net.internet()->verification().size()==8);
        CHECK(h.net.internet()->verification()==c.net.internet()->verification());
        CHECK(!c.net.approve() && !c.net.can_act());
        CHECK(!h.start_computer(Side::Black,ai::Level::Easy,false));
        CHECK(h.net.approve());
        tick();
        CHECK(h.net.playing() && c.net.playing());
    }
    void same() {
        CHECK(!h.net.pending() && !c.net.pending());
        CHECK(h.net.playing() && c.net.playing());
        CHECK(h.net.offered()==c.net.offered());
        CHECK(h.game.board()==c.game.board());
        CHECK(h.game.ending()==c.game.ending() && h.game.turn()==c.game.turn());
        CHECK(online::position_id(h.game,h.net.offered())==online::position_id(c.game,c.net.offered()));
    }
};

void invitations() {
    Pair p;
    auto text=p.invite().text();
    for (auto s:{"", "bad", "CS8N."}) CHECK(!Invite::parse(s));
    CHECK(!Invite::parse(text+"\n") && !Invite::parse(text.substr(1)));
    auto malformed=text; malformed[40]='?'; CHECK(!Invite::parse(malformed));
    p.h.net.close();
    CHECK(p.invite().text()!=text);
    Bus bus;
    Link link(std::make_unique<Mock>(bus,0),{},false);
    bus.events[0].push_back({Event::Ready,host});
    std::string data;
    auto start=Link::Clock::now();
    CHECK(link.poll_at(data,start)==Link::Result::Listening);
    bus.events[0].push_back({Event::Request,guest,Invite::parse(link.invitation())->socket});
    CHECK(link.poll_at(data,start+10min)==Link::Result::Expired && bus.accepted==0);
    Pair self;
    auto i=self.invite();
    self.bus.events[1].push_back({Event::Ready,host});
    self.join(i);
    CHECK(self.c.net.offline() && self.c.net.error()==Error::SelfInvite);
    for (auto failure:{Event::RelayFailed,Event::LoginFailed}) {
        Pair q;
        q.bus.events[0].push_back({failure});
        CHECK(q.h.net.start_online(std::make_unique<Mock>(q.bus,0)));
        q.tick();
        CHECK(q.h.net.offline() && q.h.net.error()==(failure==Event::RelayFailed?Error::Relay:Error::Login));
    }
}
void gameplay() {
    Pair p;
    auto& h=p.h.net; auto& c=p.c.net;
    p.play();
    p.bus.events[0].push_back({Event::Request,stranger,p.bus.socket});
    p.bus.events[0].push_back({Event::Message,stranger,p.bus.socket,"BYE"});
    p.bus.events[0].push_back({Event::Message,guest,std::string(32,'0'),"BYE"});
    p.tick();
    CHECK(h.can_act() && !c.can_act() && p.bus.accepted==1);
    p.bus.events[0].push_back({Event::Interrupted,guest,p.bus.socket});
    p.tick();
    CHECK(!h.can_act() && h.interrupted());
    p.bus.events[0].push_back({Event::Connected,guest,p.bus.socket});
    p.tick();
    CHECK(!h.interrupted() && h.can_act());
    CHECK(!h.play(parse_move("4h 4a").value()));
    for (auto line:{"6j 6h","1d 1e","6h 6f","1e 1f","6f 6d","1f 1g","6d 6c 7b"}) {
        auto& player=h.can_act()?h:c;
        CHECK(player.play(parse_move(line).value()) && player.pending());
        p.tick(); p.same();
    }
    CHECK(c.offer_draw()); p.tick(); p.same();
    CHECK(h.needs_answer() && h.answer(false)); p.tick(); p.same();
    CHECK(c.offer_draw()); p.tick();
    CHECK(h.answer(true)); p.tick(); p.same();
    CHECK(p.h.game.ending()==Ending::AgreedDraw);
}
void resume() {
    Pair p;
    p.play();
    CHECK(p.h.net.play(parse_move("4h 4g").value()));
    p.tick(); p.same();
    auto old=p.bus.socket;
    p.c.net.close(); p.tick();
    CHECK(p.h.net.state()==State::Lost && p.h.game.ply()==1);
    p.h.net.close();
    p.play(true);
    CHECK(p.bus.socket!=old && p.c.net.can_act() && p.h.game.ply()==1);
    p.bus.events[0].push_back({Event::Closed,guest,old});
    p.bus.events[1].push_back({Event::Message,host,old,"BYE"});
    p.tick();
    p.same();
    CHECK(p.c.net.resign()); p.tick(); p.same();
    CHECK(p.h.game.winner()==Side::Black);

    Pair q;
    CHECK(q.h.game.play(parse_move("4h 4g").value()));
    CHECK(q.c.game.play(parse_move("9h 9g").value()));
    q.join(q.invite(true));
    CHECK(q.h.net.error()==Error::Mismatch && q.c.net.error()==Error::Mismatch);
    CHECK(q.h.game.ply()==1 && q.c.game.ply()==1);
}
void reject() {
    Pair p; p.play();
    CHECK(p.h.net.play(parse_move("4h 4g").value()));
    p.bus.events[1].front().data.back()='!';
    p.tick();
    CHECK(p.c.net.error()==Error::Mismatch && p.c.game.ply()==0);
    for (std::string line:{"0 RESIGN","1 PLAY 4e 4f","BYE\n",""}) {
        Pair q; q.play();
        q.bus.events[0].push_back({Event::Message,guest,q.bus.socket,line});
        q.tick();
        CHECK(q.h.net.error()==Error::Protocol && !q.h.game.ply());
    }
    Pair bad_ack; bad_ack.play();
    CHECK(bad_ack.h.net.play(parse_move("4h 4g").value()));
    bad_ack.c.poll();
    CHECK(bad_ack.bus.events[0].front().data.starts_with("ACK 1 "));
    bad_ack.bus.events[0].front().data.back()='!';
    bad_ack.h.poll();
    CHECK(bad_ack.h.net.state()==State::Lost && bad_ack.h.net.error()==Error::Mismatch);

    Pair q; auto i=q.invite();
    q.join(i);
    q.h.net.close(); q.tick();
    CHECK(q.c.net.offline() && q.c.net.error()==Error::Cancelled);
}
} // namespace

int main() {
    try {
        invitations();
        gameplay();
        resume();
        reject();
    } catch (const std::exception& e) {
        std::cerr<<e.what()<<'\n';
        return 1;
    }
}
