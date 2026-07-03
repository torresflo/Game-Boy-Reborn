#pragma once

#include <set>
#include <vector>

#include "Common.h"

#include "AudioProcessingUnit.h"
#include "Cartridge.h"
#include "CentralProcessingUnit.h"
#include "MemoryBus.h"
#include "PixelProcessingUnit.h"
#include "Gamepad.h"

class GameBoyEmulator
{
public:
    static constexpr u32 ClockFrequencyHz = 4194304;
    static constexpr u32 CyclesPerFrame = 70224; // LinesPerFrame * TicksPerLine, ie. ClockFrequencyHz / 59.7275 Hz.
    static constexpr double SecondsPerFrame = static_cast<double>(CyclesPerFrame) / ClockFrequencyHz;

    static constexpr u32 RewindSnapshotIntervalFrames = 6;

    bool loadROM(std::string path);
    void stepOneFrame();
    void stepOneInstruction();
    bool saveRAM() const;

    bool saveState(const std::string& path) const;
    bool loadState(const std::string& path);

    std::string getQuickSaveStatePath() const;
    bool quickSaveState() const;
    bool quickLoadState();

    bool rewindStep();
    void setRewindEnabled(bool value);
    bool isRewindEnabled() const;
    u32 getRemainingRewindFrames() const;

    bool isROMLoaded() const;
    bool isPaused() const;
    void setPaused(bool value);

    void toggleBreakpoint(u16 address);
    void removeBreakpoint(u16 address);
    void clearBreakpoints();
    bool hasBreakpoint(u16 address) const;
    const std::set<u16>& getBreakpoints() const;

    const Cartridge& getCartridge() const;
    const CentralProcessingUnit& getCPU() const;
    const PixelProcessingUnit& getPPU() const;
    const AudioProcessingUnit& getAPU() const;
    const MemoryBus& getMemoryBus() const;
    Gamepad& getGamepad();

    std::vector<s16> drainAudioSamples();

private:
    static constexpr u32 RewindMaxSnapshots = 300;

    void serializeInto(std::vector<u8>& out) const;
    std::vector<u8> serializeToBuffer() const;
    bool deserializeFromBuffer(const std::vector<u8>& buffer);

    void captureRewindSnapshot();
    void clearRewindHistory();

    Cartridge cartridge;
    CentralProcessingUnit CPU;
    MemoryBus bus;
    PixelProcessingUnit PPU;
    AudioProcessingUnit APU;
    Gamepad gamepad;

    bool romLoaded = false;
    bool paused = false;

    std::set<u16> breakpoints;

    std::vector<std::vector<u8>> rewindSnapshots;
    u32 rewindWriteIndex = 0;
    u32 rewindCount = 0;
    u32 rewindFrameCounter = 0;
    bool rewindEnabled = true;
};