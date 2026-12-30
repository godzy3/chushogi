#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace lan {
bool local_address(const std::string& ip);
std::vector<std::string> local_interfaces();

// A single non-blocking IPv4 connection. The listener is closed on accept.
// No Windows headers in the public interface (raylib also declares CloseWindow).
class Tcp {
public:
    enum class Result { Idle, Connected, Line, Closed, Invalid, Failed };
    Tcp();
    ~Tcp();
    Tcp(const Tcp&)=delete;
    Tcp& operator=(const Tcp&)=delete;
    bool start(bool host,const std::string& ip,std::uint16_t port);
    Result poll(std::string& line);
    bool write(std::string_view line);
    void close();
    const std::string& peer() const;
    std::uint16_t port() const;
private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};
} // namespace lan
