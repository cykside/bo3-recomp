#pragma once
// What the processor reads of a buffer a transfer wrote, once the submission's
// fence has signalled (tests/host_read_test.cpp).
//
// A fence's memory dependency covers the device's accesses only: the Vulkan
// specification asks for a barrier from the transfer's writes to the host's
// reads as well, or the host may read what the memory held before. The
// Adreno and the K56's Mali-G57 (a job manager Mali) show the copy without
// it. On a Mali with a command stream frontend (G615, G720, G925: the
// MediaTek phones) the GPU's caches are cleaned by commands the Vulkan
// driver puts in the stream, and a barrier to the host is where the model
// asks for one (PanVK's add_memory_dependency: a device-to-host domain
// operation cleans L2). Without it Advanced Warfare's scene luminance may
// reach the title stale or as zeroes, and its exposure with it
// (renderer_resolve.cpp, ReadLuminanceBack).
#include <vulkan/vulkan.h>

namespace vk::host_read
{
    constexpr VkPipelineStageFlags kFrom = VK_PIPELINE_STAGE_TRANSFER_BIT;
    constexpr VkPipelineStageFlags kTo = VK_PIPELINE_STAGE_HOST_BIT;

    // Recorded after the copy into [offset, offset + size) of `buffer`, between
    // kFrom and kTo.
    inline VkBufferMemoryBarrier AfterTransfer(VkBuffer buffer, VkDeviceSize offset, VkDeviceSize size)
    {
        VkBufferMemoryBarrier barrier{ VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER };
        barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        barrier.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
        barrier.srcQueueFamilyIndex = barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.buffer = buffer;
        barrier.offset = offset;
        barrier.size = size;
        return barrier;
    }
}
