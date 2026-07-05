#include "RewindManager.h"

#include <algorithm>
#include <utility>

#include "GameBoyEmulator.h"

RewindManager::RewindManager(GameBoyEmulator &emulator)
    : emulator(emulator)
{
}

constexpr u32 RewindManager::getTierIntervalFrames(u32 tierIndex)
{
    u32 interval = BaseIntervalFrames;
    for(u32 i = 0; i < tierIndex; ++i)
        interval *= PromotionRatio;
    return interval;
}

constexpr double RewindManager::getSnapshotSecondsDuringRewind(u32 tierIndex)
{
    switch(tierIndex)
    {
        case 2:
        case 3:
            return 0.5; //Speed up the rewind but allows to stop it quite precisely
        default:
            return GameBoyEmulator::SecondsPerFrame * getTierIntervalFrames(tierIndex);
    }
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
    constexpr double baseSecondsPerSnapshot = GameBoyEmulator::SecondsPerFrame * BaseIntervalFrames;
    constexpr double maxAccumulatedSeconds = baseSecondsPerSnapshot * MaxAccumulatedSnapshots;

    accumulator += std::min(deltaSeconds, maxAccumulatedSeconds);

    u32 tierIndex = 0;
    while(nextSnapshotTier(tierIndex))
    {
        const double snapshotSeconds = getSnapshotSecondsDuringRewind(tierIndex);
        if(accumulator < snapshotSeconds)
            break;

        accumulator -= snapshotSeconds;
        consumeSnapshotFromTier(tierIndex);
    }

    return getNumberOfSavedFrames();
}

bool RewindManager::nextSnapshotTier(u32 &tierIndex) const
{
    for(u32 i = 0; i < NumberOfTiers; ++i)
    {
        if(!tiers[i].empty())
        {
            tierIndex = i;
            return true;
        }
    }

    return false;
}

void RewindManager::consumeSnapshotFromTier(u32 tierIndex)
{
    std::deque<std::vector<u8>>& tier = tiers[tierIndex];

    std::vector<u8> snapshot = std::move(tier.front());
    tier.pop_front();

    emulator.deserializeFromBuffer(snapshot);
    releaseBuffer(std::move(snapshot));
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
        total += static_cast<u32>(tiers[i].size()) * getTierIntervalFrames(i);
    return total;
}
