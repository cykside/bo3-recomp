#pragma once
#include <cstddef>
#include <functional>
#include <mutex>
#include <unordered_set>

// Whether a warning about `key` is the first one about it. A warning a draw
// brings on every frame (a pipeline whose shaders are not loaded, asked for
// again each time it is skipped) is then written once per thing it is about,
// not once per frame; past `cap` things nothing more is written, so what is
// remembered stays bounded however long the run.
template <class Key, class Hash = std::hash<Key>>
class SaidOnce
{
public:
    explicit SaidOnce(size_t cap) : cap_(cap) {}

    bool First(const Key& key)
    {
        std::lock_guard lock(mutex_);
        return said_.size() < cap_ && said_.insert(key).second;
    }

private:
    const size_t cap_;
    std::mutex mutex_;
    std::unordered_set<Key, Hash> said_;
};
