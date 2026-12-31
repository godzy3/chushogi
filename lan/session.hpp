#pragma once
#include "tcp.hpp"
#include "online/link.hpp"
#include "chushogi/board.hpp"
#include <chrono>

namespace lan {
enum class State { Offline, SigningIn, Listening, Connecting, Hello, Approval, Waiting, Playing, Lost };
enum class Error { None, Address, Bind, Connect, Cancelled, Timeout, Disconnected, Protocol,
                   Login, Relay, SelfInvite, Expired, Mismatch };

// The host commits every action in sequence. The guest only updates its game
// after seeing the host's confirmation, including for its own requests.
class Session {
public:
    explicit Session(chushogi::Game& game) : game_(game) {}
    bool start(bool host,const std::string& ip,std::uint16_t port);
    bool start_online(std::unique_ptr<online::Endpoint> endpoint,
                      std::optional<online::Invite> join={},bool resume=false);
    const online::Link* internet() const { return link.get(); }
    bool interrupted() const { return interrupted_; }
    bool approve();
    void poll();
    void close();

    State state() const { return state_; }
    Error error() const { return error_; }
    bool offline() const { return state_==State::Offline; }
    bool playing() const { return state_==State::Playing; }
    chushogi::Side side() const { return side_; }
    std::uint16_t port() const { return tcp.port(); }
    const std::string& peer() const { return tcp.peer(); }
    bool pending() const { return !request.empty(); }
    bool offered() const { return offer; }
    bool needs_answer() const;
    bool can_act() const;
    bool play(chushogi::Move move);
    bool resign();
    bool offer_draw();
    bool answer(bool accept);

private:
    using Clock=std::chrono::steady_clock;
    Tcp tcp;
    std::unique_ptr<online::Link> link;
    Channel& channel() { if (link) return *link; return tcp; }
    bool interrupted_=false;
    chushogi::Game& game_;
    State state_=State::Offline;
    Error error_=Error::None;
    chushogi::Side side_=chushogi::Side::Black;
    Clock::time_point since{},received{},ping{},submitted{};
    std::uint64_t sequence=0;
    std::string request;
    bool offer=false;
    bool host() const { return side_==chushogi::Side::Black; }
    void begin();
    void stop(Error reason);
    bool send(const std::string& line);
    std::string hello() const;
    bool confirm(const std::string& line);
    bool submit(std::string action);
    bool apply(std::string_view action);
    void receive(const std::string& line);
};
} // namespace lan
