#include "RewindManager.h"

#include <algorithm>
#include <utility>

#include "GameBoyEmulator.h"

RewindManager::RewindManager(GameBoyEmulator &emulator)
    : emulator(emulator)
{
}

constexpr u32 RewindManager::tierIntervalFrames(u32 tierIndex)
{
    u32 interval = BaseIntervalFrames;
    for(u32 i = 0; i < tierIndex; ++i)
        interval *= PromotionRatio;
    return interval;
}

void RewindManager::update()
{
    if(!enabled || !emulator.isROMLoaded())
        return;

    ++frameCounter;
    if(frameCounter < BaseIntervalFrames)
        return;
    frameCounter = 0;

    capture();
}

void RewindManager::capture()
{
    std::vector<u8> buffer = acquireBuffer();
    emulator.serializeInto(buffer);
    insertIntoTier(0, std::move(buffer));
}

void RewindManager::insertIntoTier(u32 tierIndex, std::vector<u8> &&buffer)
{
    std::deque<std::vector<u8>>& tier = tiers[tierIndex];

    if(tier.size() == TierCapacities[tierIndex])
    {
        std::vector<u8> evicted = std::move(tier.back());
        tier.pop_back();

        ++tierEvictionCounters[tierIndex];
        bool promote = tierIndex + 1 < NumberOfTiers
                    && tierEvictionCounters[tierIndex] % PromotionRatio == 0;

        if(promote)
            insertIntoTier(tierIndex + 1, std::move(evicted));
        else
            releaseBuffer(std::move(evicted));
    }

    tier.push_front(std::move(buffer));
}

u32 RewindManager::rewind(double deltaSeconds)
{
    constexpr double secondsPerSnapshot = GameBoyEmulator::SecondsPerFrame * BaseIntervalFrames;
    constexpr double maxAccumulatedSeconds = secondsPerSnapshot * MaxAccumulatedSnapshots;

    accumulator += std::min(deltaSeconds, maxAccumulatedSeconds);

    while(accumulator >= secondsPerSnapshot)
    {
        accumulator -= secondsPerSnapshot;
        if(!rewindStep())
            break;
    }

    return getNumberOfSavedFrames();
}

bool RewindManager::rewindStep()
{
    for(std::deque<std::vector<u8>>& tier : tiers)
    {
        if(tier.empty())
            continue;

        std::vector<u8> snapshot = std::move(tier.front());
        tier.pop_front();

        emulator.deserializeFromBuffer(snapshot);
        releaseBuffer(std::move(snapshot));
        return true;
    }

    return false;
}

std::vector<u8> RewindManager::acquireBuffer()
{
    if(freeBuffers.empty())
        return {};

    std::vector<u8> buffer = std::move(freeBuffers.back());
    freeBuffers.pop_back();
    return buffer;
}

void RewindManager::releaseBuffer(std::vector<u8> &&buffer)
{
    freeBuffers.push_back(std::move(buffer));
}

void RewindManager::setEnabled(bool value)
{
    enabled = value;
    if(!enabled)
        clear();
}

bool RewindManager::isEnabled() const
{
    return enabled;
}

void RewindManager::clear()
{
    for(std::deque<std::vector<u8>>& tier : tiers)
    {
        for(std::vector<u8>& snapshot : tier)
            releaseBuffer(std::move(snapshot));
        tier.clear();
    }

    tierEvictionCounters.fill(0);
    frameCounter = 0;
    accumulator = 0.0;
}

u32 RewindManager::getNumberOfSavedFrames() const
{
    u32 total = 0;
    for(u32 i = 0; i < NumberOfTiers; ++i)
        total += static_cast<u32>(tiers[i].size()) * tierIntervalFrames(i);
    return total;
}
