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
    link.reset();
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

bool Session::start_online(std::unique_ptr<online::Endpoint> endpoint,
                           std::optional<online::Invite> join,bool resume) {
    if (!offline()) return false;
    link.reset();
    if (!endpoint) { error_=Error::Login; return false; }
    if ((join?join->resume:resume) && (!game_.ply() || game_.ending()!=Ending::Ongoing ||
        online::position_id(game_,false).empty())) { error_=Error::Mismatch; return false; }
    side_=join?Side::White:Side::Black;
    link=std::make_unique<online::Link>(std::move(endpoint),join,resume);
    error_=Error::None;
    state_=State::SigningIn;
    since=Clock::now();
    return true;
}

std::string Session::hello() const {
    if (!link) return greeting;
    if (!link->resume()) return "CHUSHOGI-NET 1 NEW";
    return "CHUSHOGI-NET 1 "+online::position_id(game_,false);
}

void Session::stop(Error reason) {
    channel().close();
    interrupted_=false;
    state_=playing() && reason!=Error::None ? State::Lost : State::Offline;
    error_=reason;
    request.clear();
    offer=false;
}

void Session::close() {
    channel().write("BYE");
    stop(Error::None);
}

bool Session::send(const std::string& line) {
    if (channel().write(line)) return true;
    stop(Error::Disconnected);
    return false;
}

void Session::begin() {
    if (!link || !link->resume()) game_=Game{};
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
           (offline() || (playing() && game_.turn()==side_ && !offer && !pending() && !interrupted_));
}

bool Session::needs_answer() const {
    return playing() && offer && game_.turn()!=side_ && !pending() && !interrupted_;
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
    if (host()) return apply(action) && confirm(line);
    submitted=Clock::now();
    request=line;
    return send(line);
}

bool Session::confirm(const std::string& line) {
    if (!link) return send(line);
    const auto digest=online::position_id(game_,offer);
    if (digest.empty()) { stop(Error::Mismatch); return false; }
    submitted=Clock::now();
    request="ACK "+std::to_string(sequence)+" "+digest;
    return send(line+"|"+digest);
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
    if (state_==State::Hello && host()) {
        if (line!=hello()) {
            if (link) send("MISMATCH");
            stop(link?Error::Mismatch:Error::Protocol);
            return;
        }
        if (send("WAIT")) state_=State::Approval;
    } else if (link && state_==State::Hello && !host() && line=="MISMATCH") {
        stop(Error::Mismatch);
    } else if (state_==State::Hello && !host() && line=="WAIT") {
        state_=State::Waiting;
    } else if (state_==State::Waiting && line=="START") {
        begin();
    } else if (playing()) {
        if (line=="PING") { send("PONG"); return; }
        if (line=="PONG") return;
        if (link && host() && pending()) {
            if (line!=request) { stop(Error::Mismatch); return; }
            request.clear();
            return;
        }
        const auto prefix=std::to_string(sequence)+" ";
        const auto actor=offer ? opposite(game_.turn()) : game_.turn();
        const bool verify=link && !host();
        const auto split=verify ? line.find('|') : line.npos;
        const auto action=std::string_view(line).substr(0,split);
        // White needs a matching outstanding request to accept its own action.
        const bool valid=host() ? actor==Side::White :
            (actor==Side::White ? request==action : !pending());
        if (!valid || !action.starts_with(prefix) ||
            (verify && (split==line.npos || line.size()-split!=65))) {
            stop(Error::Protocol);
            return;
        }
        const auto old_ply=game_.ply();
        const auto old_end=game_.ending();
        if (!apply(action.substr(prefix.size()))) { stop(Error::Protocol); return; }
        request.clear();
        if (host()) confirm(line);
        else if (verify) {
            const auto digest=online::position_id(game_,offer);
            if (line.substr(split+1)!=digest) {
                if (game_.ply()!=old_ply || game_.ending()!=old_end) game_.undo();
                stop(Error::Mismatch);
                return;
            }
            send("ACK "+std::to_string(sequence)+" "+digest);
        }
    } else stop(Error::Protocol);
}

void Session::poll() {
    if (offline() || state_==State::Lost) return;
    const auto now=Clock::now();
    std::string line;
    switch (channel().poll(line)) {
    case Channel::Result::Listening: state_=State::Listening; since=now; return;
    case Channel::Result::Connecting: state_=State::Connecting; since=now; return;
    case Channel::Result::LoginFailed: stop(Error::Login); return;
    case Channel::Result::RelayFailed: stop(Error::Relay); return;
    case Channel::Result::SelfInvite: stop(Error::SelfInvite); return;
    case Channel::Result::Expired: stop(Error::Expired); return;
    case Channel::Result::Interrupted: interrupted_=true; break;
    case Channel::Result::Restored: interrupted_=false; break;
    case Channel::Result::Connected:
        state_=State::Hello;
        since=now;
        if (!host()) send(hello());
        return;
    case Channel::Result::Invalid: stop(Error::Protocol); return;
    case Channel::Result::Closed:
    case Channel::Result::Failed:
        stop(state_==State::Connecting ? Error::Connect : Error::Disconnected);
        return;
    case Channel::Result::Line:
        received=now;
        receive(line);
        break;
    case Channel::Result::Idle: break;
    }
    if (playing()) {
        if (now-received>(link?45s:25s) || (link && pending() && now-submitted>45s))
            stop(Error::Timeout);
        else if (!interrupted_ && now-ping>=5s) { send("PING"); ping=now; }
    } else if (state_==State::SigningIn && now-since>45s) {
        stop(Error::Timeout);
    } else if ((state_==State::Connecting || state_==State::Hello) && now-since>(link?30s:10s)) {
        stop(Error::Timeout);
    } else if ((state_==State::Approval || state_==State::Waiting) && now-since>90s) {
        stop(Error::Timeout);
    }
}
} // namespace lan
