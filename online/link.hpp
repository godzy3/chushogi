#pragma once
#include "lan/channel.hpp"
#include "chushogi/board.hpp"
#include <chrono>
#include <filesystem>
#include <memory>
#include <optional>

namespace online {
struct Invite {
    std::string host, socket;
    bool resume = false;
    static std::optional<Invite> parse(std::string_view text);
    std::string text() const;
};

// The SDK supplies the sender and socket independently of the payload.
struct Event {
    enum Kind { Idle, Ready, Request, Connected, Message, Interrupted, Restored, Closed,
                LoginFailed, RelayFailed, Failed } kind = Idle;
    std::string user, socket, data;
};

struct Endpoint {
    virtual ~Endpoint() = default;
    virtual Event poll() = 0;
    virtual bool bind(const std::string& socket, bool hosting) = 0;
    virtual bool accept(const std::string& remote, const std::string& socket) = 0;
    virtual bool send(std::string_view data) = 0;
};

enum class Setup { Available, NoSdk, NoConfig };
Setup setup(const std::filesystem::path& folder);
std::unique_ptr<Endpoint> login(const std::filesystem::path& folder);

// An invite names one random EOS socket. Bind it to the first matching
// remote account, then require human approval before starting a game.
class Link final : public lan::Channel {
public:
    using Clock = std::chrono::steady_clock;
    Link(std::unique_ptr<Endpoint> endpoint, std::optional<Invite> join, bool resume);
    Result poll(std::string& line) override { return poll_at(line, Clock::now()); }
    Result poll_at(std::string& line, Clock::time_point now);
    bool write(std::string_view line) override;
    void close() override;
    bool hosting() const { return hosting_; }
    bool resume() const { return invite_.resume; }
    std::string invitation() const;
    std::string verification() const;
    int remaining() const;
private:
    std::unique_ptr<Endpoint> endpoint_;
    const bool hosting_;
    Invite invite_;
    std::string local_, remote_, verification_;
    Clock::time_point expires_{};
    bool connected_ = false;
};

// A consistency check, independent of EOS identity and encryption.
std::string position_id(const chushogi::Game& game, bool draw_offer);
} // namespace online
