#include "session.hpp"
#include "chushogi/record.hpp"
#include <algorithm>

namespace lan {
using namespace chushogi;
using namespace std::chrono_literals;
namespace {
constexpr auto greeting="CHUSHOGI-LAN 1";
}

bool Session::start(bool hosting,const std::string& ip,std::uint16_t port) {
    if (!offline()) return false;
    error_=Error::None;
    if (!local_address(ip) || (!port && !hosting)) {
        error_=Error::Address;
        return false;
    }
    if (!tcp.start(hosting,ip,port)) {
        error_=hosting ? Error::Bind : Error::Connect;
        return false;
    }
    side_=hosting ? Side::Black : Side::White;
    state_=hosting ? State::Listening : State::Connecting;
    since=Clock::now();
    return true;
}

void Session::stop(Error reason) {
    tcp.close();
    state_=playing() && reason!=Error::None ? State::Lost : State::Offline;
    error_=reason;
    request.clear();
    offer=false;
}

void Session::close() {
    tcp.write("BYE");
    stop(Error::None);
}

bool Session::send(const std::string& line) {
    if (tcp.write(line)) return true;
    stop(Error::Disconnected);
    return false;
}

void Session::begin() {
    game_=Game{};
    state_=State::Playing;
    sequence=0;
    received=ping=Clock::now();
}

bool Session::approve() {
    if (state_!=State::Approval || !send("START")) return false;
    begin();
    return true;
}

bool Session::can_act() const {
    return game_.ending()==Ending::Ongoing &&
           (offline() || (playing() && game_.turn()==side_ && !offer && !pending()));
}

bool Session::needs_answer() const {
    return playing() && offer && game_.turn()!=side_ && !pending();
}

bool Session::play(Move move) {
    if (!playing() || !can_act()) return false;
    if (!host()) {
        auto legal=game_.moves_from(move.from);
        if (std::ranges::find(legal,move)==legal.end()) return false;
    }
    return submit("PLAY "+move_text(move));
}

bool Session::resign() { return playing() && can_act() && submit("RESIGN"); }
bool Session::offer_draw() { return playing() && can_act() && submit("DRAW"); }
bool Session::answer(bool accept) { return needs_answer() && submit(accept?"YES":"NO"); }

bool Session::submit(std::string action) {
    auto line=std::to_string(sequence)+" "+action;
    if (host()) {
        if (!apply(action)) return false;
    } else {
        request=line;
    }
    return send(line);
}

bool Session::apply(std::string_view action) {
    if (game_.ending()!=Ending::Ongoing) return false;
    if (offer) {
        if (action=="YES") {
            if (!game_.agree_draw()) return false;
        } else if (action!="NO") return false;
        offer=false;
    } else if (action=="DRAW") {
        offer=true;
    } else if (action=="RESIGN") {
        if (!game_.resign()) return false;
    } else if (action.starts_with("PLAY ")) {
        auto text=action.substr(5);
        auto move=parse_move(text);
        if (!move || text!=move_text(*move) || !game_.play(*move)) return false;
    } else return false;
    ++sequence;
    return true;
}

void Session::receive(const std::string& line) {
    if (line=="BYE") {
        stop(playing() ? Error::Disconnected : Error::Cancelled);
        return;
    }
    if (state_==State::Hello && host() && line==greeting) {
        if (send("WAIT")) state_=State::Approval;
    } else if (state_==State::Hello && !host() && line=="WAIT") {
        state_=State::Waiting;
    } else if (state_==State::Waiting && line=="START") {
        begin();
    } else if (playing()) {
        if (line=="PING") { send("PONG"); return; }
        if (line=="PONG") return;
        const auto prefix=std::to_string(sequence)+" ";
        const auto actor=offer ? opposite(game_.turn()) : game_.turn();
        // White needs a matching outstanding request to accept its own action.
        const bool valid=host() ? actor==Side::White :
            (actor==Side::White ? request==line : !pending());
        if (!valid || !line.starts_with(prefix) || !apply(std::string_view(line).substr(prefix.size()))) {
            stop(Error::Protocol);
            return;
        }
        request.clear();
        if (host()) send(line);
    } else stop(Error::Protocol);
}

void Session::poll() {
    if (offline() || state_==State::Lost) return;
    const auto now=Clock::now();
    std::string line;
    switch (tcp.poll(line)) {
    case Tcp::Result::Connected:
        state_=State::Hello;
        since=now;
        if (!host()) send(greeting);
        return;
    case Tcp::Result::Invalid: stop(Error::Protocol); return;
    case Tcp::Result::Closed:
    case Tcp::Result::Failed:
        stop(state_==State::Connecting ? Error::Connect : Error::Disconnected);
        return;
    case Tcp::Result::Line:
        received=now;
        receive(line);
        break;
    case Tcp::Result::Idle: break;
    }
    if (playing()) {
        if (now-received>25s) stop(Error::Timeout);
        else if (now-ping>=5s) { send("PING"); ping=now; }
    } else if ((state_==State::Connecting || state_==State::Hello) && now-since>10s) {
        stop(Error::Timeout);
    } else if ((state_==State::Approval || state_==State::Waiting) && now-since>90s) {
        stop(Error::Timeout);
    }
}
} // namespace lan
