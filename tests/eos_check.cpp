#include "lan/session.hpp"
#include <chrono>
#include <filesystem>
#include <iostream>
#include <thread>

// An explicit development check. Never log identifiers or pass invites on
// the command line. Running CTest must not create a Device ID or sign in.
int main(int argc,char** argv) {
    if (argc!=2 || std::string_view(argv[1])!="--login") {
        std::cerr<<"Use eos_check --login to contact Epic and test Device ID login.\n";
        return 2;
    }
    const auto folder=std::filesystem::absolute(argv[0]).parent_path();
    switch (online::setup(folder)) {
    case online::Setup::NoSdk:
        std::cerr<<"This build does not include the EOS SDK.\n";
        return 3;
    case online::Setup::NoConfig:
        std::cerr<<"Missing or invalid chushogi-eos.ini next to eos_check.exe.\n";
        return 4;
    case online::Setup::Available: break;
    }
    chushogi::Game game;
    lan::Session session(game);
    if (!session.start_online(online::login(folder))) {
        std::cerr<<"EOS initialization failed.\n";
        return 5;
    }
    using namespace std::chrono_literals;
    auto wait_for_login=[&] {
        while (session.state()==lan::State::SigningIn) {
            session.poll();
            std::this_thread::sleep_for(10ms);
        }
    };
    wait_for_login();
    if (session.state()!=lan::State::Listening ||
        !online::Invite::parse(session.internet()->invitation())) {
        switch (session.error()) {
        case lan::Error::Login: std::cerr<<"Device ID sign-in failed.\n"; break;
        case lan::Error::Relay: std::cerr<<"Could not enforce relay-only policy.\n"; break;
        case lan::Error::Timeout: std::cerr<<"Epic sign-in timed out.\n"; break;
        default: std::cerr<<"Could not start an invitation.\n"; break;
        }
        return 6;
    }
    auto invite=online::Invite::parse(session.internet()->invitation());
    session.close();
    // Use the same profile to check that re-login reuses the device,
    // rejecting a self-invite before any peer traffic is attempted.
    if (!session.start_online(online::login(folder),invite)) return 7;
    wait_for_login();
    if (!session.offline() || session.error()!=lan::Error::SelfInvite) {
        session.close();
        std::cerr<<"Device ID re-login or self-invite check failed.\n";
        return 8;
    }
    std::cout<<"Device ID sign-in OK. Relay-only policy set. Invitation created and cancelled.\n"
             <<"Re-login OK. Self-invite rejected.\n"
             <<"A second device is required to verify game traffic.\n";
}
