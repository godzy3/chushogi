#include "match.hpp"
#include "chushogi/record.hpp"
#include <chrono>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <thread>

using namespace gui;
using lan::State;
using lan::Error;
using namespace std::chrono_literals;
#define CHECK(...) do { if (!(__VA_ARGS__)) throw std::runtime_error( \
    std::string("line ") + std::to_string(__LINE__) + ": " #__VA_ARGS__); } while (false)

namespace {
constexpr auto local="127.0.0.1";

void until(auto condition,auto tick) {
    const auto limit=std::chrono::steady_clock::now()+2s;
    while (!condition()) {
        CHECK(std::chrono::steady_clock::now()<limit);
        tick();
        std::this_thread::sleep_for(1ms);
    }
}

struct Pair {
    Match h,c;
    void wait(auto done) {
        until(done,[&]{ h.poll(); c.poll(); });
    }
    void connect() {
        CHECK(h.net.start(true,local,0));
        CHECK(h.net.port()>0);
        CHECK(c.net.start(false,local,h.net.port()));
        wait([&]{ return h.net.state()==State::Approval && c.net.state()==State::Waiting; });
        CHECK(h.net.peer()==local && c.net.peer()==local);
        CHECK(!c.net.approve() && !c.net.can_act() && !h.net.can_act());
    }
    void start() {
        connect();
        CHECK(h.net.approve());
        wait([&]{return c.net.playing();});
        CHECK(h.net.can_act() && !c.net.can_act());
        CHECK(h.net.side()==Side::Black && c.net.side()==Side::White);
        CHECK(h.game.ply()==0 && c.game.ply()==0);
    }
    void same() {
        CHECK(h.game.board()==c.game.board() && h.game.turn()==c.game.turn());
        CHECK(h.game.ending()==c.game.ending() && h.game.winner()==c.game.winner());
        std::ostringstream a,b;
        CHECK(write_record(a,h.game) && write_record(b,c.game) && a.str()==b.str());
    }
    void move(const char* text) {
        auto move=parse_move(text).value();
        auto& m=h.net.can_act()?h:c;
        auto ply=m.game.ply();
        m.commit(move);
        if (&m==&c) CHECK(c.game.ply()==ply && c.net.pending() && !c.net.can_act());
        wait([&]{return h.game.ply()==ply+1 && c.game.ply()==ply+1;});
        same();
        CHECK(h.animation==move && c.animation==move && h.captured==c.captured && h.moving==c.moving);
    }
};

void setup() {
    for (const auto ip:{"127.0.0.1","192.168.1.1","10.1.2.3","172.16.0.1","172.31.255.254","169.254.1.1"})
        CHECK(lan::local_address(ip));
    for (const auto ip:{"","example","localhost","0.0.0.0","172.15.0.1","172.32.0.1","192.0.2.1","192.168.1.256"})
        CHECK(!lan::local_address(ip));
    Pair p;
    p.h.commit(parse_move("4h 4g").value());
    p.c.game.resign();
    CHECK(!p.c.net.start(false,local,0) && p.c.net.error()==Error::Address);
    CHECK(p.h.net.start(true,local,0));
    CHECK(!p.c.net.start(true,local,p.h.net.port()) && p.c.net.error()==Error::Bind);
    p.h.net.close();
    p.connect();
    CHECK(p.h.game.ply()==1 && p.c.game.ending()==Ending::Resignation);
    p.h.net.close();
    p.wait([&]{return p.c.net.offline();});
    CHECK(p.h.game.ply()==1 && p.c.game.ending()==Ending::Resignation);
    p.start();
    p.same();
}

void opening() {
    Pair p;
    p.start();
    CHECK(!p.c.click({4,8}) && !p.c.net.resign() && !p.c.net.offer_draw());
    CHECK(!p.c.start_computer(Side::Black,ai::Level::Easy,true));
    CHECK(!p.h.start_computer(Side::White,ai::Level::Easy,false));
    CHECK(!p.h.net.play(parse_move("4h 4a").value()));
    p.move("4h 4g");
    p.h.undo();
    p.c.replace(Game{});
    CHECK(p.h.game.ply()==1 && p.c.game.ply()==1);
    CHECK(!p.c.net.play(parse_move("4e 4a").value()));
    for (auto line:{"4e 4f","4g 4f","1d 1e","4f 4e","1e 1f"}) p.move(line);
    CHECK(p.h.click({4,5}) && p.h.click({4,4}) && p.h.dialog==Dialog::Promote);
    CHECK(p.h.game.ply()==6 && p.c.game.ply()==6);
    p.h.decide(true);
    p.wait([&]{return p.c.game.ply()==7;});
    CHECK(p.c.animation && p.c.animation->promote);
    CHECK(p.c.net.resign() && !p.c.net.resign());
    p.wait([&]{return p.c.game.ending()==Ending::Resignation;});
    CHECK(p.c.game.winner()==Side::Black);
    p.same();
}

void lion_and_draw() {
    Pair p;
    p.start();
    p.move("6j 6h");
    p.move("1d 1e");
    p.move("6h 6g 6h");
    CHECK(p.c.net.offer_draw());
    p.wait([&]{return p.h.net.needs_answer() && p.c.net.offered();});
    CHECK(!p.c.net.can_act() && !p.c.net.answer(true) && p.h.net.answer(false));
    p.wait([&]{return p.c.net.can_act();});
    p.move("1e 1f");
    CHECK(p.h.net.offer_draw());
    p.wait([&]{return p.c.net.needs_answer();});
    CHECK(p.c.net.answer(true) && !p.c.net.answer(false));
    p.wait([&]{return p.c.game.ending()==Ending::AgreedDraw;});
    CHECK(!p.h.net.can_act() && !p.c.net.can_act());
    p.same();
}

void disconnect() {
    Pair p;
    p.start();
    p.move("4h 4g");
    p.h.net.close();
    p.wait([&]{return p.c.net.state()==State::Lost;});
    CHECK(!p.c.net.can_act() && p.c.net.error()==Error::Disconnected);
    p.c.net.close();
    CHECK(p.c.net.offline() && p.c.net.can_act() && p.c.game.ply()==1);
    p.same();
}

// One independent Windows process per seat, including Winsock startup/shutdown.
void paired_game(bool host) {
    Match m;
    auto& net=m.net;
    auto wait=[&](auto ready) { until(ready,[&]{m.poll();}); };
    if (host) {
        CHECK(net.start(true,local,0));
        std::cout<<net.port()<<std::endl;
        wait([&]{return net.state()==State::Approval;});
        CHECK(net.approve());
    } else {
        std::uint16_t port;
        CHECK(std::cin>>port);
        CHECK(net.start(false,local,port));
        wait([&]{return net.playing();});
    }
    Game expected;
    for (auto line:{"4h 4g","4e 4f","4g 4f","1d 1e","4f 4e","1e 1f","4e 4d+"}) {
        auto move=parse_move(line).value();
        if (expected.turn()==net.side()) CHECK(net.play(move));
        CHECK(expected.play(move));
        wait([&]{return m.game.ply()==expected.ply();});
        CHECK(expected.board()==m.game.board() && expected.turn()==m.game.turn());
    }
    if (!host) CHECK(net.offer_draw());
    else {
        wait([&]{return net.needs_answer();});
        CHECK(net.answer(true));
    }
    wait([&]{return m.game.ending()==Ending::AgreedDraw;});
    if (host) wait([&]{return net.state()==State::Lost;});
    else net.close();
}

void invalid_host() {
    lan::Tcp server;
    Match c;
    CHECK(server.start(true,local,0));
    CHECK(c.net.start(false,local,server.port()));
    std::string line;
    until([&]{return server.poll(line)==lan::Tcp::Result::Line;},[&]{c.poll();});
    CHECK(line=="CHUSHOGI-LAN 1");
    CHECK(server.write("WAIT") && server.write("START") && server.write("0 PLAY 4h 4g"));
    until([&]{return c.game.ply()==1;},[&]{c.poll();});
    CHECK(c.net.play(parse_move("4e 4f").value()));
    until([&]{return server.poll(line)==lan::Tcp::Result::Line;},[&]{c.poll();});
    CHECK(line=="1 PLAY 4e 4f");
    CHECK(server.write("1 RESIGN")); // A host cannot substitute a different request.
    until([&]{return c.net.state()==State::Lost;},[&]{c.poll();});
    CHECK(c.net.error()==Error::Protocol && c.game.ply()==1 && c.game.ending()==Ending::Ongoing);
}

void invalid_peer() {
    for (auto line:{"0 PLAY 4h 4g","0 PLAY 4e 4f","1 PLAY 4e 4a","1 PLAY 04e 4f","1 YES","1 RESIGN\t"}) {
        Match h;
        lan::Tcp client;
        std::string reply;
        CHECK(h.net.start(true,local,0));
        CHECK(client.start(false,local,h.net.port()));
        until([&]{return client.poll(reply)==lan::Tcp::Result::Connected;},[&]{h.poll();});
        CHECK(client.write("CHUSHOGI-LAN 1"));
        until([&]{return h.net.state()==State::Approval;},[&]{h.poll();});
        CHECK(h.net.approve());
        if (std::string_view(line)!="0 PLAY 4h 4g") CHECK(h.net.play(parse_move("4h 4g").value()));
        const auto board=h.game.board();
        CHECK(client.write(line));
        until([&]{return h.net.state()==State::Lost;},[&]{h.poll();});
        CHECK(h.net.error()==Error::Protocol && h.game.board()==board && h.game.ending()==Ending::Ongoing);
    }
}
} // namespace

int main(int argc,char** argv) {
    try {
        if (argc==2) {
            const std::string mode=argv[1];
            CHECK(mode=="--host" || mode=="--guest");
            paired_game(mode=="--host");
            return 0;
        }
        setup();
        opening();
        lion_and_draw();
        disconnect();
        invalid_host();
        invalid_peer();
    } catch (const std::exception& e) {
        std::cerr<<e.what()<<'\n';
        return 1;
    }
}
