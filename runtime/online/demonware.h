#pragma once
// A stand-in for the publisher's lobby service of MW3's multiplayer, and of
// Advanced Warfare's.
//
// Beside Xbox LIVE, MW3 logs on to its publisher's servers: the lobby service
// keeps the player's rank and classes, hands out the playlists and the time,
// and takes reports. The title ends an online game it cannot log on from. On
// the console it reaches the lobby through an Xbox LSP: it asks Live whether
// the logon includes the service, enumerates the title servers of a name it
// has, turns one's address into a secure one and opens one TCP stream to a
// port of it, on which nothing is encrypted (the console's security gateway
// did that).
//
// Nothing here opens a socket. The kernel answers those four steps
// (kernel/xam.cpp, kernel/net.cpp) with what is below, and the stream it
// "connects" is a Lobby: what the title sends is parsed here, in this process,
// and what it receives was written here. So the title's parsers
// never see a byte a stranger wrote, and no port is opened for the lobby.
// What players must share comes from the online service (service.h): the
// playlists.
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>

namespace online::demonware
{
    // The Live service the title's lobby is behind: the one the title asks
    // Live about before it looks for its servers (kernel/xam.cpp), 0 until it
    // has asked. Each title with a lobby asks about one service, by a number
    // in its own executable, in one place and before it lists the title
    // servers, so the number is the title's to say and none is written here.
    uint32_t LspService();
    void NoteLspService(uint32_t service);

    // The address the title's one title server is listed under (198.18.0.1,
    // of a block set aside for tests that is never routed; no host socket
    // uses it) and the lobby's port.
    constexpr uint32_t kServerAddress = 0xC6120001;
#if defined(GHOSTS_TITLE_MP)
    constexpr uint16_t kLobbyPort = 1023;   // seen: the title's connection to the title server
#elif defined(AW_TITLE_MP)
    constexpr uint16_t kLobbyPort = 1027;
#elif defined(BO3_TITLE)
    constexpr uint16_t kLobbyPort = 1029;
#else
    constexpr uint16_t kLobbyPort = 1020;
#endif

    // Whether there is a lobby to log on to: MW3's multiplayer or Advanced
    // Warfare's, signed in to Live (online::Live()).
    bool Served();

    // One stream to the lobby, as the title's socket sees it.
    class Lobby
    {
    public:
        virtual ~Lobby() = default;
        // What the title wrote. Whole messages in it are answered at once.
        virtual void Send(const uint8_t* bytes, size_t size) = 0;
        // Up to `room` bytes of the answers, without waiting; 0 when none.
        virtual size_t Receive(uint8_t* out, size_t room) = 0;
        virtual bool Readable() = 0;
        // The lobby hung up, on bytes that are not its protocol.
        virtual bool Closed() = 0;
    };
    // The player logged on, and the folder players' files are kept in.
    std::shared_ptr<Lobby> Connect(uint64_t xuid, const std::filesystem::path& files);
#if defined(BO3_TITLE)
    // Black Ops III's session, listed again: what it offers to a probe has
    // changed (XNetQosListen), and a listing carries that.
    void Relist();
#endif

    // A request to one of the publisher's web servers (kernel/xhttp.cpp), from
    // the player with that XUID: its reply, or false for a server nothing
    // here stands in for. Advanced Warfare's multiplayer logs on with one,
    // before it connects to the lobby.
    bool Http(const std::string& host, const std::string& path, const std::string& body, uint64_t xuid,
              std::string& reply);
}
