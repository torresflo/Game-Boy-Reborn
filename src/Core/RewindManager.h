#pragma once

#include <array>
#include <deque>
#include <vector>

#include "Common.h"

class GameBoyEmulator;

class RewindManager
{
public:
    explicit RewindManager(GameBoyEmulator& emulator);

    void update();
    u32 rewind(double deltaSeconds);

    void setEnabled(bool value);
    bool isEnabled() const;

    void clear();

    u32 getNumberOfSavedFrames() const;

private:
    static constexpr u32 BaseIntervalFrames = 6;
    static constexpr u32 NumberOfTiers = 4;
    static constexpr std::array<u32, NumberOfTiers> TierCapacities = {150, 80, 40, 40};
    static constexpr u32 PromotionRatio = 4;
    static constexpr u32 MaxAccumulatedSnapshots = 5;

    static constexpr u32 getTierIntervalFrames(u32 tierIndex);
    static constexpr double getSnapshotSecondsDuringRewind(u32 tierIndex);

    void capture();
    void insertIntoTier(u32 tierIndex, std::vector<u8>&& buffer);
    bool nextSnapshotTier(u32& tierIndex) const;
    void consumeSnapshotFromTier(u32 tierIndex);

    std::vector<u8> acquireBuffer();
    void releaseBuffer(std::vector<u8>&& buffer);

    GameBoyEmulator& emulator;

    std::array<std::deque<std::vector<u8>>, NumberOfTiers> tiers;
    std::array<u32, NumberOfTiers> tierEvictionCounters{};
    std::vector<std::vector<u8>> freeBuffers;

    u32 frameCounter = 0;
    double accumulator = 0.0;
    bool enabled = true;
};
