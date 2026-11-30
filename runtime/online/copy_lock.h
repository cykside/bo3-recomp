#pragma once
// Which running copy of a save folder this is: 0 for the only one, 1 for a
// second started beside it from the same folder, and so on. The player is the
// folder's profile plus this number (players.cpp), so two copies of one folder
// are two players, and a copy that is alone in its folder is always the same
// player, whatever else runs on the machine.
//
// The number used to be how many copies of any title were running on the
// machine (the first free UDP port above the shared one). A game started
// while another game, or another folder's copy, was running was then a
// different player from the one it is when started alone: its XUIDs were one
// higher, and what it saved under them (the rank, the classes, Black Ops
// III's online stats and loadouts) was not found by the next run.
//
// The number is held as a lock on `copy<N>.lock` in the folder for as long as
// the object lives; the system drops it when the process ends, however it
// ends. The files stay: only their locks mean anything. Where the folder
// cannot hold a lock at all the copy is the first.
#include <cstdint>
#include <filesystem>
#include <string>
#include <system_error>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <cerrno>
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif

namespace online
{
    class CopyLock
    {
    public:
        explicit CopyLock(const std::filesystem::path& folder)
        {
            std::error_code ec;
            std::filesystem::create_directories(folder, ec);
            for (uint32_t number = 0; number < kMost; number++)
            {
                const std::filesystem::path file = folder / ("copy" + std::to_string(number) + ".lock");
                bool heldByAnother = false;
                if (Take(file, heldByAnother)) { number_ = number; return; }
                if (!heldByAnother) return;   // no locks here: the first copy
            }
        }
        ~CopyLock() { Drop(); }
        CopyLock(const CopyLock&) = delete;
        CopyLock& operator=(const CopyLock&) = delete;

        uint32_t Number() const { return number_; }

    private:
        static constexpr uint32_t kMost = 64;

#ifdef _WIN32
        bool Take(const std::filesystem::path& file, bool& heldByAnother)
        {
            // Shared with nobody: a second open fails for as long as this one
            // is held.
            handle_ = CreateFileW(file.c_str(), GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
            if (handle_ != INVALID_HANDLE_VALUE) return true;
            heldByAnother = GetLastError() == ERROR_SHARING_VIOLATION;
            return false;
        }
        void Drop()
        {
            if (handle_ != INVALID_HANDLE_VALUE) CloseHandle(handle_);
            handle_ = INVALID_HANDLE_VALUE;
        }
        HANDLE handle_ = INVALID_HANDLE_VALUE;
#else
        bool Take(const std::filesystem::path& file, bool& heldByAnother)
        {
            const int fd = ::open(file.c_str(), O_RDWR | O_CREAT | O_CLOEXEC, 0644);
            if (fd < 0) return false;
            if (::flock(fd, LOCK_EX | LOCK_NB) == 0) { fd_ = fd; return true; }
            heldByAnother = errno == EWOULDBLOCK;
            ::close(fd);
            return false;
        }
        void Drop()
        {
            if (fd_ >= 0) ::close(fd_);
            fd_ = -1;
        }
        int fd_ = -1;
#endif
        uint32_t number_ = 0;
    };
}
