#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>

#include "tcp.hpp"
#include <algorithm>
#include <utility>

namespace lan {
namespace {
constexpr std::size_t max_line=96;
struct Winsock {
    WSADATA data{};
    bool ready=WSAStartup(MAKEWORD(2,2),&data)==0;
    ~Winsock() { if (ready) WSACleanup(); }
};

bool allowed(in_addr addr) {
    const auto ip=ntohl(addr.s_addr);
    return ip==0x7f000001 || (ip>>24)==10 || (ip>>20)==0xac1 ||
           (ip>>16)==0xc0a8 || (ip>>16)==0xa9fe;
}

std::string text(in_addr addr) {
    char value[INET_ADDRSTRLEN]{};
    return InetNtopA(AF_INET,&addr,value,sizeof value) ? value : "";
}

bool nonblocking(SOCKET s) {
    u_long enabled=1;
    return ioctlsocket(s,FIONBIO,&enabled)==0;
}
} // namespace

bool local_address(const std::string& ip) {
    in_addr addr{};
    return ip.find('\0')==std::string::npos && InetPtonA(AF_INET,ip.c_str(),&addr)==1 && allowed(addr);
}

std::vector<std::string> local_interfaces() {
    std::vector<std::string> result;
    Winsock wsa;
    ULONG bytes=16384;
    for (int attempt=0;wsa.ready && attempt<3;++attempt) {
        std::vector<unsigned char> buffer(bytes);
        auto* head=reinterpret_cast<IP_ADAPTER_ADDRESSES*>(buffer.data());
        auto status=GetAdaptersAddresses(AF_INET,GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST |
                                         GAA_FLAG_SKIP_DNS_SERVER | GAA_FLAG_SKIP_FRIENDLY_NAME,
                                         nullptr,head,&bytes);
        if (status==ERROR_BUFFER_OVERFLOW) continue;
        if (status!=NO_ERROR) break;
        for (auto* adapter=head;adapter;adapter=adapter->Next) {
            if (adapter->OperStatus!=IfOperStatusUp) continue;
            for (auto* address=adapter->FirstUnicastAddress;address;address=address->Next) {
                const auto* sa=address->Address.lpSockaddr;
                if (!sa || sa->sa_family!=AF_INET) continue;
                const auto addr=reinterpret_cast<const sockaddr_in*>(sa)->sin_addr;
                auto ip=text(addr);
                if (allowed(addr) && !ip.empty() && ip!="127.0.0.1" && std::ranges::find(result,ip)==result.end())
                    result.push_back(std::move(ip));
            }
        }
        break;
    }
    result.emplace_back("127.0.0.1");
    return result;
}

struct Tcp::Impl {
    Winsock wsa;
    SOCKET sock=INVALID_SOCKET;
    bool listening=false, connecting=false;
    std::string peer, input, output;
    std::uint16_t port=0;

    ~Impl() { if (sock!=INVALID_SOCKET) closesocket(sock); }

    bool flush() {
        if (output.empty()) return true;
        const int n=send(sock,output.data(),int(output.size()),0);
        if (n==SOCKET_ERROR) return WSAGetLastError()==WSAEWOULDBLOCK;
        if (n==0) return false;
        output.erase(0,n);
        return true;
    }

    Result establish() {
        if (listening) {
            sockaddr_in from{};
            int size=sizeof from;
            SOCKET incoming=accept(sock,reinterpret_cast<sockaddr*>(&from),&size);
            if (incoming==INVALID_SOCKET)
                return WSAGetLastError()==WSAEWOULDBLOCK ? Result::Idle : Result::Failed;
            if (!allowed(from.sin_addr) || !nonblocking(incoming)) {
                closesocket(incoming);
                return Result::Idle;
            }
            closesocket(sock);
            sock=incoming;
            peer=text(from.sin_addr);
            listening=false;
        } else {
            fd_set ready{},errors{};
            FD_SET(sock,&ready);
            FD_SET(sock,&errors);
            timeval immediate{};
            const auto rc=select(0,nullptr,&ready,&errors,&immediate);
            if (rc==0) return Result::Idle;
            int error=0,size=sizeof error;
            if (rc<0 || FD_ISSET(sock,&errors) ||
                getsockopt(sock,SOL_SOCKET,SO_ERROR,reinterpret_cast<char*>(&error),&size)!=0 || error)
                return Result::Failed;
            connecting=false;
        }
        return Result::Connected;
    }
};

Tcp::Tcp()=default;
Tcp::~Tcp()=default;
const std::string& Tcp::peer() const {
    static const std::string empty;
    return impl?impl->peer:empty;
}
std::uint16_t Tcp::port() const { return impl?impl->port:0; }

bool Tcp::start(bool host,const std::string& ip,std::uint16_t port) {
    close();
    auto connection=std::make_unique<Impl>();
    if (!connection->wsa.ready || !local_address(ip) || (!host && !port)) return false;
    sockaddr_in addr{};
    addr.sin_family=AF_INET;
    addr.sin_port=htons(port);
    InetPtonA(AF_INET,ip.c_str(),&addr.sin_addr);
    auto& s=connection->sock;
    s=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    if (s==INVALID_SOCKET || !nonblocking(s)) return false;
    if (host) {
        const BOOL on=TRUE;
        if (setsockopt(s,SOL_SOCKET,SO_EXCLUSIVEADDRUSE,reinterpret_cast<const char*>(&on),sizeof on) ||
            bind(s,reinterpret_cast<sockaddr*>(&addr),sizeof addr) || listen(s,1)) return false;
        int size=sizeof addr;
        if (getsockname(s,reinterpret_cast<sockaddr*>(&addr),&size)) return false;
        connection->port=ntohs(addr.sin_port);
        connection->listening=true;
    } else {
        if (connect(s,reinterpret_cast<sockaddr*>(&addr),sizeof addr)==SOCKET_ERROR &&
            WSAGetLastError()!=WSAEWOULDBLOCK) return false;
        connection->peer=ip;
        connection->port=port;
        connection->connecting=true;
    }
    impl=std::move(connection);
    return true;
}

void Tcp::close() { impl.reset(); }

bool Tcp::write(std::string_view line) {
    if (!impl || impl->listening || impl->connecting || line.empty() || line.size()>max_line ||
        impl->output.size()+line.size()+1>4096) return false;
    impl->output.append(line).push_back('\n');
    return impl->flush();
}

Tcp::Result Tcp::poll(std::string& line) {
    if (!impl) return Result::Closed;
    auto& c=*impl;
    if (c.listening || c.connecting) return c.establish();
    if (!c.flush()) return Result::Failed;
    auto end=c.input.find('\n');
    if (end==std::string::npos) {
        char buf[512];
        int n=recv(c.sock,buf,sizeof buf,0);
        if (n==SOCKET_ERROR) return WSAGetLastError()==WSAEWOULDBLOCK ? Result::Idle : Result::Failed;
        if (n==0) return Result::Closed;
        c.input.append(buf,n);
        end=c.input.find('\n');
    }
    if (end==std::string::npos) return c.input.size()<=max_line ? Result::Idle : Result::Invalid;
    if (!end || end>max_line) return Result::Invalid;
    line=c.input.substr(0,end);
    c.input.erase(0,end+1);
    for (unsigned char ch:line) if (ch<32 || ch>126) return Result::Invalid;
    return Result::Line;
}
} // namespace lan
