#pragma once
#include <string>
#include <string_view>

namespace lan {
// One message at a time, in order. Never expose a byte stream to the rules.
class Channel {
public:
    enum class Result { Idle, Listening, Connecting, Connected, Line, Closed, Invalid, Failed,
                        LoginFailed, RelayFailed, SelfInvite, Expired, Interrupted, Restored };
    virtual ~Channel() = default;
    virtual Result poll(std::string& line) = 0;
    virtual bool write(std::string_view line) = 0;
    virtual void close() = 0;
};
} // namespace lan
