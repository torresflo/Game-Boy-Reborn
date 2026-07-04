#pragma once

#include <vector>

#include "Common.h"

class GameBoyEmulator;

class RewindManager
{
public:
    static constexpr u32 SnapshotIntervalFrames = 6;

    explicit RewindManager(GameBoyEmulator& emulator);

    void update();
    u32 rewind(double deltaSeconds);

    void setEnabled(bool value);
    bool isEnabled() const;

    void clear();

    u32 getNumberOfSavedFrames() const;

private:
    static constexpr u32 MaxSnapshots = 300;
    static constexpr u32 MaxAccumulatedSnapshots = 5;

    bool rewindStep();

    GameBoyEmulator& emulator;

    std::vector<std::vector<u8>> snapshots;
    u32 writeIndex = 0;
    u32 snapshotCounter = 0;
    u32 frameCounter = 0;
    double accumulator = 0.0;
    bool enabled = true;
};
