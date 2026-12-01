#pragma once
// Which record of the display the presenter follows: the rule alone, with no
// device in it (tests/present_clock_test.cpp); presenter.cpp CreateDevice
// applies it.
//
// On Android the swapchain is not the driver's. Android's Vulkan loader
// (libvulkan, swapchain.cpp) makes every VkSwapchainKHR itself, over the
// driver's VK_ANDROID_native_buffer, and keeps VK_GOOGLE_display_timing for
// it. It knows nothing of VK_KHR_present_wait: a driver that lists it has the
// extension passed through, and vkWaitForPresentKHR goes to the driver with a
// swapchain handle that is the loader's object, not the driver's. On MediaTek
// Mali phones (system driver r44p1, and PanVK builds) that call jumped to
// 0xffffffffffffffff from the present wait thread: SIGBUS BUS_ADRALN, every
// run that reached the screen (cases C0084, C0093, C0099/C0102). So on
// Android present wait is never used, whatever the driver says.
namespace vk::present_clock
{
    enum class Clock
    {
        // vkWaitForPresentKHR on a thread of its own: desktop drivers, whose
        // swapchain is their own.
        PresentWait,
        // The swapchain's record of its presents, a few frames late: Android.
        DisplayTiming,
        // Neither: the guest's blank keeps its own clock.
        None,
    };

    // [androidLoader]: the swapchain is Android's loader's. [presentWait]: the
    // device lists VK_KHR_present_id and VK_KHR_present_wait with both
    // features. [displayTiming]: it lists VK_GOOGLE_display_timing.
    constexpr Clock Choose(bool androidLoader, bool presentWait, bool displayTiming)
    {
        if (androidLoader) return displayTiming ? Clock::DisplayTiming : Clock::None;
        return presentWait ? Clock::PresentWait : Clock::None;
    }
}
