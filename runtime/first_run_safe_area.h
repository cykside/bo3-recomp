#pragma once

// The first run's safe-area screens (first_run_safe_area.cpp).
namespace safe_area
{
    // The first controller's profile was read and holds nothing of the
    // title's: a first run is starting. Called by XamUserReadProfileSettings.
    void FreshProfile();
}
