#include "RewindManager.h"

#include <algorithm>

#include "GameBoyEmulator.h"

RewindManager::RewindManager(GameBoyEmulator &emulator)
    : emulator(emulator)
{
}

void RewindManager::update()
{
    if(!enabled || !emulator.isROMLoaded())
        return;

    ++frameCounter;
    if(frameCounter < SnapshotIntervalFrames)
        return;
    frameCounter = 0;

    if(snapshots.size() != MaxSnapshots)
        snapshots.resize(MaxSnapshots);

    std::vector<u8>& snapshot = snapshots[writeIndex];
    writeIndex = (writeIndex + 1) % MaxSnapshots;
    snapshotCounter = std::min(snapshotCounter + 1, MaxSnapshots);

    emulator.serializeInto(snapshot);
}

u32 RewindManager::rewind(double deltaSeconds)
{
    constexpr double secondsPerSnapshot = GameBoyEmulator::SecondsPerFrame * SnapshotIntervalFrames;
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
    if(snapshotCounter == 0)
        return false;

    writeIndex = (writeIndex + MaxSnapshots - 1) % MaxSnapshots;
    --snapshotCounter;

    emulator.deserializeFromBuffer(snapshots[writeIndex]);
    return true;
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
    writeIndex = 0;
    snapshotCounter = 0;
    frameCounter = 0;
    accumulator = 0.0;
}

u32 RewindManager::getNumberOfSavedFrames() const
{
    return snapshotCounter * SnapshotIntervalFrames;
}
