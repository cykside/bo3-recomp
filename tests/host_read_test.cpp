// What the processor reads of a buffer a transfer wrote
// (runtime/gpu/vulkan/host_read.h): the barrier from the transfer's writes to
// the host's reads, over the range copied. Without it a command stream Mali
// (MediaTek G615/G720/G925) may hand Advanced Warfare's exposure a stale
// luminance (aw-recomp #9/#19, C0081).
#include "host_read.h"

#include <cstdio>
#include <cstring>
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
    using namespace vk::host_read;

    VkBuffer buffer;   // a handle that is not null, of whichever type the platform's is
    std::memset(&buffer, 0x5A, sizeof buffer);
    const VkBufferMemoryBarrier b = AfterTransfer(buffer, 4096, 1024);
    Check(b.sType == VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER && b.pNext == nullptr, "a buffer memory barrier");
    Check(b.srcAccessMask == VK_ACCESS_TRANSFER_WRITE_BIT, "from the copy's writes");
    Check(b.dstAccessMask == VK_ACCESS_HOST_READ_BIT, "to the processor's reads");
    Check(b.srcQueueFamilyIndex == VK_QUEUE_FAMILY_IGNORED && b.dstQueueFamilyIndex == VK_QUEUE_FAMILY_IGNORED,
          "no ownership transfer");
    Check(std::memcmp(&b.buffer, &buffer, sizeof buffer) == 0 && b.offset == 4096 && b.size == 1024,
          "over the range copied");
    Check(kFrom == VK_PIPELINE_STAGE_TRANSFER_BIT && kTo == VK_PIPELINE_STAGE_HOST_BIT,
          "between the transfer stage and the host's");

    const VkBufferMemoryBarrier whole = AfterTransfer(buffer, 0, VK_WHOLE_SIZE);
    Check(whole.offset == 0 && whole.size == VK_WHOLE_SIZE, "or the whole buffer");

    if (g_failures) return 1;
    std::printf("host-read: all checks passed\n");
    return 0;
}
