// Which record of the display the presenter follows
// (runtime/gpu/vulkan/present_clock.h): never VK_KHR_present_wait under
// Android's loader, whose swapchain the driver does not know. MediaTek Mali
// phones that list present wait crashed in vkWaitForPresentKHR (SIGBUS,
// pc 0xffffffffffffffff on the present wait thread; cases C0084, C0093,
// C0099/C0102).
#include "present_clock.h"

#include <cstdio>
#include <string>

namespace
{
    int g_failures = 0;

    void Check(bool ok, const std::string& what)
    {
        if (ok) return;
        g_failures++;
        std::printf("FAILED: %s\n", what.c_str());
    }
}

int main()
{
    using namespace vk::present_clock;

    // Android: the loader's swapchain, whatever the driver lists.
    Check(Choose(true, true, true) == Clock::DisplayTiming,
          "a Mali that lists present wait follows the loader's display timing");
    Check(Choose(true, true, false) == Clock::None,
          "present wait is not used under Android's loader even with nothing else");
    Check(Choose(true, false, true) == Clock::DisplayTiming, "an Adreno follows display timing");
    Check(Choose(true, false, false) == Clock::None, "no record of the display");

    // Desktop: the driver's own swapchain.
    Check(Choose(false, true, false) == Clock::PresentWait, "a desktop driver's present wait");
    Check(Choose(false, true, true) == Clock::PresentWait, "present wait first on the desktop");
    Check(Choose(false, false, true) == Clock::None, "display timing is Android's loader's");
    Check(Choose(false, false, false) == Clock::None, "nothing on the desktop");

    static_assert(Choose(true, true, true) != Clock::PresentWait, "never present wait on Android");

    if (g_failures) return 1;
    std::printf("present clock: all checks passed\n");
    return 0;
}
