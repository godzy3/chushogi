#include "link.hpp"
#ifdef CHUSHOGI_EOS
#include <eos_sdk.h>
#include <eos_connect.h>
#include <eos_p2p.h>
#include <algorithm>
#include <array>
#include <deque>
#include <fstream>
#include <map>

namespace online {
namespace {
using Result = EOS_EResult;
using Config = std::map<std::string,std::string>;

Config read_config(const std::filesystem::path& folder) {
    std::ifstream file(folder/"chushogi-eos.ini");
    Config config;
    std::string line;
    while (std::getline(file,line)) {
        if (line.empty() || line.front()=='#') continue;
        const auto pos=line.find('=');
        if (pos==line.npos || pos+1==line.size() || line.size()>512 ||
            !std::ranges::all_of(line,[](unsigned char c){return c>=33 && c<=126;}) ||
            !config.emplace(line.substr(0,pos),line.substr(pos+1)).second) return {};
    }
    for (auto key:{"ProductId","SandboxId","DeploymentId","ClientId","ClientSecret"})
        if (!config.contains(key)) return {};
    return config;
}

struct Runtime {
    bool ready=false;
    Runtime() {
        EOS_InitializeOptions options{};
        options.ApiVersion=EOS_INITIALIZE_API_LATEST;
        options.ProductName="Chu Shogi";
        options.ProductVersion="0.8.0";
        ready=EOS_Initialize(&options)==Result::EOS_Success;
    }
    ~Runtime() { if (ready) EOS_Shutdown(); }
};

std::string id_text(EOS_ProductUserId id) {
    char buf[EOS_PRODUCTUSERID_MAX_LENGTH+1]{};
    int32_t size=sizeof buf;
    if (!id || EOS_ProductUserId_ToString(id,buf,&size)!=Result::EOS_Success) return {};
    return buf;
}

class EosEndpoint final : public Endpoint {
    EOS_HPlatform platform{};
    EOS_HConnect connect{};
    EOS_HP2P p2p{};
    EOS_ProductUserId local{},peer{};
    EOS_P2P_SocketId socket{};
    EOS_NotificationId requests{},established{},closed{},interrupted{},expiration{};
    std::deque<Event> queue;
    bool failed=false, refreshing=false;
    // All SDK calls, including Tick and notification callbacks, run on the UI thread.
    template<class T> static EosEndpoint& self(const T* data) {
        return *static_cast<EosEndpoint*>(data->ClientData);
    }
    void push(Event event) {
        if (queue.size()<32) queue.push_back(std::move(event));
        else failed=true;
    }
    template<class T> static void notice(const T* info,Event::Kind kind) {
        auto& e=self(info);
        if (info->LocalUserId!=e.local || !info->SocketId) return;
        e.push({kind,id_text(info->RemoteUserId),info->SocketId->SocketName,{}});
    }
    static void EOS_CALL on_request(const EOS_P2P_OnIncomingConnectionRequestInfo* info) {
        notice(info,Event::Request);
    }
    static void EOS_CALL on_connected(const EOS_P2P_OnPeerConnectionEstablishedInfo* info) {
        if (info->NetworkType!=EOS_ENetworkConnectionType::EOS_NCT_RelayedConnection) {
            self(info).push({Event::RelayFailed});
            return;
        }
        notice(info,Event::Connected);
    }
    static void EOS_CALL on_interrupt(const EOS_P2P_OnPeerConnectionInterruptedInfo* info) {
        notice(info,Event::Interrupted);
    }
    static void EOS_CALL on_close(const EOS_P2P_OnRemoteConnectionClosedInfo* info) {
        notice(info,Event::Closed);
    }
    static void EOS_CALL renew(const EOS_Connect_AuthExpirationCallbackInfo* info) {
        auto& e=self(info);
        if (e.local==info->LocalUserId && !e.refreshing) e.authenticate();
    }
    // Subscribe only to this invitation. Guests never listen for requests.
    bool bind(const std::string& name,bool hosting) override {
        if (!local || socket.ApiVersion || name.empty() || name.size()>=sizeof socket.SocketName)
            return false;
        socket.ApiVersion=EOS_P2P_SOCKETID_API_LATEST;
        std::copy(name.begin(),name.end(),socket.SocketName);
        if (hosting) {
            EOS_P2P_AddNotifyPeerConnectionRequestOptions r{};
            r.ApiVersion=EOS_P2P_ADDNOTIFYPEERCONNECTIONREQUEST_API_LATEST;
            r.LocalUserId=local;
            r.SocketId=&socket;
            requests=EOS_P2P_AddNotifyPeerConnectionRequest(p2p,&r,this,on_request);
            if (!requests) return false;
        }
        EOS_P2P_AddNotifyPeerConnectionEstablishedOptions e{};
        e.ApiVersion=EOS_P2P_ADDNOTIFYPEERCONNECTIONESTABLISHED_API_LATEST;
        e.LocalUserId=local;
        e.SocketId=&socket;
        established=EOS_P2P_AddNotifyPeerConnectionEstablished(p2p,&e,this,on_connected);
        EOS_P2P_AddNotifyPeerConnectionInterruptedOptions i{};
        i.ApiVersion=EOS_P2P_ADDNOTIFYPEERCONNECTIONINTERRUPTED_API_LATEST;
        i.LocalUserId=local;
        i.SocketId=&socket;
        interrupted=EOS_P2P_AddNotifyPeerConnectionInterrupted(p2p,&i,this,on_interrupt);
        EOS_P2P_AddNotifyPeerConnectionClosedOptions c{};
        c.ApiVersion=EOS_P2P_ADDNOTIFYPEERCONNECTIONCLOSED_API_LATEST;
        c.LocalUserId=local;
        c.SocketId=&socket;
        closed=EOS_P2P_AddNotifyPeerConnectionClosed(p2p,&c,this,on_close);
        EOS_Connect_AddNotifyAuthExpirationOptions a{};
        a.ApiVersion=EOS_CONNECT_ADDNOTIFYAUTHEXPIRATION_API_LATEST;
        expiration=EOS_Connect_AddNotifyAuthExpiration(connect,&a,this,renew);
        return established && interrupted && closed && expiration;
    }
    static void EOS_CALL logged_in(const EOS_Connect_LoginCallbackInfo* info) {
        auto& e=self(info);
        if (!e.local && info->ResultCode==Result::EOS_InvalidUser && info->ContinuanceToken) {
            // Only for a new Device ID. Never replace a returning player on refresh.
            EOS_Connect_CreateUserOptions create{};
            create.ApiVersion=EOS_CONNECT_CREATEUSER_API_LATEST;
            create.ContinuanceToken=info->ContinuanceToken;
            EOS_Connect_CreateUser(e.connect,&create,&e,created_user);
            return;
        }
        finish_login(info);
    }
    static void EOS_CALL created_user(const EOS_Connect_CreateUserCallbackInfo* info) {
        finish_login(info);
    }
    template<class T> static void finish_login(const T* info) {
        auto& e=self(info);
        e.refreshing=false;
        if (info->ResultCode!=Result::EOS_Success || !info->LocalUserId ||
            (e.local && e.local!=info->LocalUserId)) {
            e.push({Event::LoginFailed});
            return;
        }
        if (e.local) return; // Token refresh, not a new invite.
        e.local=info->LocalUserId;
        e.push({Event::Ready,id_text(e.local),{},{}});
    }
    void authenticate() {
        refreshing=true;
        EOS_Connect_Credentials credentials{};
        credentials.ApiVersion=EOS_CONNECT_CREDENTIALS_API_LATEST;
        credentials.Type=EOS_EExternalCredentialType::EOS_ECT_DEVICEID_ACCESS_TOKEN;
        EOS_Connect_UserLoginInfo user{};
        user.ApiVersion=EOS_CONNECT_USERLOGININFO_API_LATEST;
        user.DisplayName="ChuShogi";
        EOS_Connect_LoginOptions options{};
        options.ApiVersion=EOS_CONNECT_LOGIN_API_LATEST;
        options.Credentials=&credentials;
        options.UserLoginInfo=&user;
        EOS_Connect_Login(connect,&options,this,logged_in);
    }
    static void EOS_CALL created(const EOS_Connect_CreateDeviceIdCallbackInfo* info) {
        if (info->ResultCode==Result::EOS_Success || info->ResultCode==Result::EOS_DuplicateNotAllowed)
            self(info).authenticate();
        else self(info).push({Event::LoginFailed});
    }
public:
    explicit EosEndpoint(const Config& config) {
        EOS_Platform_Options options{};
        options.ApiVersion=EOS_PLATFORM_OPTIONS_API_LATEST;
        options.ProductId=config.at("ProductId").c_str();
        options.SandboxId=config.at("SandboxId").c_str();
        options.DeploymentId=config.at("DeploymentId").c_str();
        options.ClientCredentials.ClientId=config.at("ClientId").c_str();
        options.ClientCredentials.ClientSecret=config.at("ClientSecret").c_str();
        options.Flags=EOS_PF_DISABLE_OVERLAY;
        options.TickBudgetInMilliseconds=4;
        platform=EOS_Platform_Create(&options);
        if (!platform) { push({Event::LoginFailed}); return; }
        p2p=EOS_Platform_GetP2PInterface(platform);
        connect=EOS_Platform_GetConnectInterface(platform);
        if (!p2p || !connect) { push({Event::LoginFailed}); return; }
        EOS_P2P_SetRelayControlOptions control{};
        control.ApiVersion=EOS_P2P_SETRELAYCONTROL_API_LATEST;
        control.RelayControl=EOS_ERelayControl::EOS_RC_ForceRelays;
        if (EOS_P2P_SetRelayControl(p2p,&control)!=Result::EOS_Success) {
            push({Event::RelayFailed});
            return;
        }
        EOS_Connect_CreateDeviceIdOptions device{};
        device.ApiVersion=EOS_CONNECT_CREATEDEVICEID_API_LATEST;
        device.DeviceModel="Windows PC";
        EOS_Connect_CreateDeviceId(connect,&device,this,created);
    }
    ~EosEndpoint() override {
        if (!platform) return;
        if (expiration) EOS_Connect_RemoveNotifyAuthExpiration(connect,expiration);
        if (requests) EOS_P2P_RemoveNotifyPeerConnectionRequest(p2p,requests);
        if (established) EOS_P2P_RemoveNotifyPeerConnectionEstablished(p2p,established);
        if (interrupted) EOS_P2P_RemoveNotifyPeerConnectionInterrupted(p2p,interrupted);
        if (closed) EOS_P2P_RemoveNotifyPeerConnectionClosed(p2p,closed);
        if (peer) {
            EOS_P2P_CloseConnectionOptions options{};
            options.ApiVersion=EOS_P2P_CLOSECONNECTION_API_LATEST;
            options.LocalUserId=local;
            options.RemoteUserId=peer;
            options.SocketId=&socket;
            EOS_P2P_CloseConnection(p2p,&options);
        }
        EOS_Platform_Release(platform);
    }
    bool accept(const std::string& remote,const std::string& name) override {
        if (!local || peer || !socket.ApiVersion || name!=socket.SocketName) return false;
        const auto user=EOS_ProductUserId_FromString(remote.c_str());
        if (!user || user==local || !EOS_ProductUserId_IsValid(user)) return false;
        peer=user;
        if (requests) {
            EOS_P2P_RemoveNotifyPeerConnectionRequest(p2p,requests);
            requests=EOS_INVALID_NOTIFICATIONID;
        }
        EOS_P2P_AcceptConnectionOptions options{};
        options.ApiVersion=EOS_P2P_ACCEPTCONNECTION_API_LATEST;
        options.LocalUserId=local;
        options.RemoteUserId=peer;
        options.SocketId=&socket;
        return EOS_P2P_AcceptConnection(p2p,&options)==Result::EOS_Success;
    }
    bool send(std::string_view data) override {
        if (!peer) return false;
        EOS_P2P_SendPacketOptions options{};
        options.ApiVersion=EOS_P2P_SENDPACKET_API_LATEST;
        options.LocalUserId=local;
        options.RemoteUserId=peer;
        options.SocketId=&socket;
        options.Reliability=EOS_EPacketReliability::EOS_PR_ReliableOrdered;
        options.bAllowDelayedDelivery=EOS_TRUE;
        options.bDisableAutoAcceptConnection=EOS_TRUE;
        options.DataLengthBytes=uint32_t(data.size());
        options.Data=data.data();
        return EOS_P2P_SendPacket(p2p,&options)==Result::EOS_Success;
    }
    Event poll() override {
        if (platform) EOS_Platform_Tick(platform);
        if (failed) return {Event::Failed};
        if (!queue.empty()) {
            auto event=std::move(queue.front());
            queue.pop_front();
            return event;
        }
        if (!peer) return {};
        std::array<char,4096> buffer{};
        EOS_P2P_ReceivePacketOptions options{};
        options.ApiVersion=EOS_P2P_RECEIVEPACKET_API_LATEST;
        options.LocalUserId=local;
        options.MaxDataSizeBytes=uint32_t(buffer.size());
        EOS_ProductUserId sender{};
        EOS_P2P_SocketId source{};
        uint8_t channel{};
        uint32_t length{};
        auto status=EOS_P2P_ReceivePacket(p2p,&options,&sender,&source,&channel,buffer.data(),&length);
        if (status==Result::EOS_NotFound) return {};
        if (status!=Result::EOS_Success || channel!=0 || length>buffer.size()) return {Event::Failed};
        return {Event::Message,id_text(sender),source.SocketName,std::string(buffer.data(),length)};
    }
};
} // namespace

Setup setup(const std::filesystem::path& folder) {
    return read_config(folder).empty()?Setup::NoConfig:Setup::Available;
}

std::unique_ptr<Endpoint> login(const std::filesystem::path& folder) {
    auto cfg=read_config(folder);
    if (cfg.empty()) return {};
    static Runtime sdk;
    if (!sdk.ready) return {};
    return std::make_unique<EosEndpoint>(cfg);
}
} // namespace online
#else
namespace online {
Setup setup(const std::filesystem::path&) { return Setup::NoSdk; }
std::unique_ptr<Endpoint> login(const std::filesystem::path&) { return {}; }
} // namespace online
#endif
