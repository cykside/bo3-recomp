// runtime/exit_guard.h: once armed, exit() runs the report and ends the
// process with the armed status, and no destructor registered before the
// latest Arm() runs -- the destructors that, on a phone, leave the audio
// client's binder thread reading a destroyed table (C0057).
//
// A process has to end for this, so the check runs itself as a child:
//   exit-guard-test                          every case below, each a child
//   exit-guard-test child <case> <file>      one case
// The child writes to <file> what ran, a word a line: "report" from the
// armed report, "destroyed" from the destructor of a static.
//
//   * armed: a static made, then Arm(report, 7), then exit(0): status 7,
//     "report" once, and the static is not destroyed.
//   * unarmed, the control: the same static and exit(0) with no Arm: status
//     0 and "destroyed" -- so the armed case's missing line is the guard's.
//   * armed twice: a second Arm(other, 9) registers again and changes
//     neither the report nor the status: status 7, "report" once.
//   * made after: a static made after the latest Arm() is destroyed, before
//     the report (the limit the header states): "destroyed", then "report".
#include "exit_guard.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
#ifndef _WIN32
#include <sys/wait.h>
#endif

namespace
{
    const char* g_file = nullptr;

    void Note(const char* word)
    {
        if (std::FILE* f = std::fopen(g_file, "a"))
        {
            std::fprintf(f, "%s\n", word);
            std::fclose(f);
        }
    }

    struct Static
    {
        ~Static() { Note("destroyed"); }
    };

    // Made on first use, so its destructor is registered at that moment.
    void MakeStatic()
    {
        static Static made;
        (void)made;
    }

    void Report() { Note("report"); }
    void OtherReport() { Note("other report"); }

    int Child(const std::string& which)
    {
        if (which == "armed")
        {
            MakeStatic();
            exit_guard::Arm(Report, 7);
        }
        else if (which == "unarmed")
        {
            MakeStatic();
        }
        else if (which == "twice")
        {
            MakeStatic();
            exit_guard::Arm(Report, 7);
            exit_guard::Arm(OtherReport, 9);
        }
        else if (which == "after")
        {
            exit_guard::Arm(Report, 7);
            MakeStatic();
        }
        else
        {
            return 100;
        }
        std::exit(0);
    }

    int g_failures = 0;

    void Check(bool ok, const std::string& what)
    {
        if (ok) return;
        g_failures++;
        std::fprintf(stderr, "FAIL: %s\n", what.c_str());
    }

    struct Ran
    {
        int status = -1;
        std::vector<std::string> lines;
    };

    Ran Run(const std::string& self, const std::string& which)
    {
        const std::filesystem::path file =
            std::filesystem::temp_directory_path() / ("exit_guard_test_" + which + ".txt");
        std::filesystem::remove(file);
        std::string command = "\"" + self + "\" child " + which + " \"" + file.string() + "\"";
#ifdef _WIN32
        // cmd.exe drops the first and last quote of a line that has more.
        command = "\"" + command + "\"";
#endif
        Ran ran;
        const int result = std::system(command.c_str());
#ifdef _WIN32
        ran.status = result;
#else
        ran.status = WIFEXITED(result) ? WEXITSTATUS(result) : -1;
#endif
        std::ifstream in(file);
        for (std::string line; std::getline(in, line);) ran.lines.push_back(line);
        in.close();
        std::filesystem::remove(file);
        return ran;
    }

    using Lines = std::vector<std::string>;
}

int main(int argc, char** argv)
{
    if (argc == 4 && std::strcmp(argv[1], "child") == 0)
    {
        g_file = argv[3];
        return Child(argv[2]);
    }
    const std::string self = std::filesystem::absolute(argv[0]).string();

    const Ran armed = Run(self, "armed");
    Check(armed.status == 7, "armed: status " + std::to_string(armed.status) + ", not 7");
    Check(armed.lines == Lines{ "report" }, "armed: the report once and no destructor");

    const Ran unarmed = Run(self, "unarmed");
    Check(unarmed.status == 0, "unarmed: status " + std::to_string(unarmed.status) + ", not 0");
    Check(unarmed.lines == Lines{ "destroyed" }, "unarmed: the static is destroyed");

    const Ran twice = Run(self, "twice");
    Check(twice.status == 7, "armed twice: status " + std::to_string(twice.status) + ", not 7");
    Check(twice.lines == Lines{ "report" }, "armed twice: the first report once, nothing else");

    const Ran after = Run(self, "after");
    Check(after.status == 7, "made after: status " + std::to_string(after.status) + ", not 7");
    Check(after.lines == (Lines{ "destroyed", "report" }),
          "made after: the later static is destroyed, then the report");

    if (g_failures)
    {
        std::fprintf(stderr, "%d failure(s)\n", g_failures);
        return 1;
    }
    std::printf("exit guard: 4 cases passed\n");
    return 0;
}
