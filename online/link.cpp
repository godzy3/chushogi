#include "link.hpp"
#include "chushogi/record.hpp"
#include <algorithm>
#include <array>
#include <sstream>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <bcrypt.h>

namespace online {
using namespace std::chrono_literals;
namespace {
bool hex_id(std::string_view id) {
    return id.size()==32 && id.find_first_not_of("0123456789abcdef")==id.npos;
}
std::string hex(const auto& bytes) {
    std::string result;
    constexpr char digits[]="0123456789abcdef";
    for (auto byte:bytes) {
        result+=digits[byte>>4];
        result+=digits[byte&15];
    }
    return result;
}
std::string sha256(std::string data) {
    std::array<unsigned char,32> bytes{};
    if (BCryptHash(BCRYPT_SHA256_ALG_HANDLE,nullptr,0,reinterpret_cast<PUCHAR>(data.data()),
                   ULONG(data.size()),bytes.data(),ULONG(bytes.size()))<0) return {};
    return hex(bytes);
}
std::string new_socket() {
    std::array<unsigned char,16> bytes{};
    if (BCryptGenRandom(nullptr,bytes.data(),ULONG(bytes.size()),BCRYPT_USE_SYSTEM_PREFERRED_RNG)<0)
        return {};
    return hex(bytes);
}
bool valid_message(std::string_view s) {
    return !s.empty() && s.size()<=128 &&
        std::ranges::all_of(s,[](unsigned char c){return c>=32 && c<=126;});
}
} // namespace

std::string position_id(const chushogi::Game& game,bool draw_offer) {
    std::ostringstream s;
    if (!chushogi::write_record(s,game)) return {};
    // Include history (repetition), actual piece kinds, turn and outcome.
    s << int(game.turn()) << int(game.ending()) << draw_offer;
    for (int y=1;y<=chushogi::board_size;++y) {
        for (int x=1;x<=chushogi::board_size;++x) {
            auto p=game.board().at({x,y});
            s.put(p ? char(1+int(p->kind)+64*int(p->side)) : 0);
        }
    }
    return sha256(s.str());
}

std::optional<Invite> Invite::parse(std::string_view text) {
    if (text.size()!=70 || (!text.starts_with("CS8N.") && !text.starts_with("CS8R.")) ||
        text[37]!='.' || !hex_id(text.substr(5,32)) || !hex_id(text.substr(38))) return {};
    return Invite{std::string(text.substr(5,32)),std::string(text.substr(38)),text[3]=='R'};
}
std::string Invite::text() const {
    return (resume?"CS8R.":"CS8N.")+host+"."+socket;
}

Link::Link(std::unique_ptr<Endpoint> endpoint,std::optional<Invite> join,bool resume)
    : endpoint_(std::move(endpoint)), hosting_(!join),
      invite_(join.value_or(Invite{"","",resume})) {}

std::string Link::invitation() const {
    if (!hosting_ || !remote_.empty() || local_.empty() || remaining()<=0) return {};
    return invite_.text();
}
int Link::remaining() const {
    return int(std::chrono::ceil<std::chrono::seconds>(expires_-Clock::now()).count());
}
std::string Link::verification() const {
    return verification_;
}

Link::Result Link::poll_at(std::string& line,Clock::time_point now) {
    if (!endpoint_) return Result::Closed;
    if (hosting_ && !connected_ && !local_.empty() && now>=expires_) return Result::Expired;
    auto event=endpoint_->poll();
    switch (event.kind) {
    case Event::Idle: return Result::Idle;
    case Event::LoginFailed: return Result::LoginFailed;
    case Event::RelayFailed: return Result::RelayFailed;
    case Event::Failed: return Result::Failed;
    case Event::Ready:
        if (!local_.empty() || !hex_id(event.user)) return Result::LoginFailed;
        local_=event.user;
        if (hosting_) {
            invite_.host=local_;
            invite_.socket=new_socket();
            if (invite_.socket.empty() || !endpoint_->bind(invite_.socket,true)) return Result::Failed;
            expires_=now+10min;
            return Result::Listening;
        }
        if (!hex_id(invite_.host) || !hex_id(invite_.socket)) return Result::Invalid;
        if (invite_.host==local_) return Result::SelfInvite;
        if (!endpoint_->bind(invite_.socket,false)) return Result::Failed;
        remote_=invite_.host;
        return endpoint_->accept(remote_,invite_.socket)?Result::Connecting:Result::Failed;
    default: break;
    }
    if (local_.empty() || !hex_id(event.user) || event.user==local_ || event.socket!=invite_.socket)
        return Result::Idle;
    if (event.kind==Event::Request && hosting_ && remote_.empty()) {
        remote_=event.user;
        return endpoint_->accept(remote_,invite_.socket)?Result::Connecting:Result::Failed;
    }
    if (event.user!=remote_) return Result::Idle;
    switch (event.kind) {
    case Event::Closed: return Result::Closed;
    case Event::Connected:
        if (connected_) return Result::Restored;
        // A fresh comparison code for this invitation and both authenticated
        // accounts. Do not display a persistent identifier or the invite itself.
        verification_=sha256(invite_.text()+(hosting_?remote_:local_)).substr(0,8);
        if (verification_.empty()) return Result::Failed;
        connected_=true;
        return Result::Connected;
    case Event::Interrupted: return Result::Interrupted;
    case Event::Restored: return Result::Restored;
    case Event::Message:
        if (!connected_ || !valid_message(event.data)) return Result::Invalid;
        line=std::move(event.data);
        return Result::Line;
    default: return Result::Idle;
    }
}

bool Link::write(std::string_view line) {
    return connected_ && endpoint_ && valid_message(line) && endpoint_->send(line);
}
void Link::close() {
    endpoint_.reset();
    connected_=false;
    invite_={};
    local_.clear();
    remote_.clear();
    verification_.clear();
}
} // namespace online
