#include "Cartridge.h"

#include <filesystem>
#include <fstream>
#include <format>

#include "Save/SaveStateReader.h"
#include "Save/SaveStateWriter.h"
#include "MBC/MemoryBankController.h"
#include "MBC/MemoryBankControllerFactory.h"

const std::vector<std::string> Cartridge::RomTypes =
{
    "ROM ONLY",
    "MBC1",
    "MBC1+RAM",
    "MBC1+RAM+BATTERY",
    "0x04 ???",
    "MBC2",
    "MBC2+BATTERY",
    "0x07 ???",
    "ROM+RAM 1",
    "ROM+RAM+BATTERY 1",
    "0x0A ???",
    "MMM01",
    "MMM01+RAM",
    "MMM01+RAM+BATTERY",
    "0x0E ???",
    "MBC3+TIMER+BATTERY",
    "MBC3+TIMER+RAM+BATTERY 2",
    "MBC3",
    "MBC3+RAM 2",
    "MBC3+RAM+BATTERY 2",
    "0x14 ???",
    "0x15 ???",
    "0x16 ???",
    "0x17 ???",
    "0x18 ???",
    "MBC5",
    "MBC5+RAM",
    "MBC5+RAM+BATTERY",
    "MBC5+RUMBLE",
    "MBC5+RUMBLE+RAM",
    "MBC5+RUMBLE+RAM+BATTERY",
    "0x1F ???",
    "MBC6",
    "0x21 ???",
    "MBC7+SENSOR+RUMBLE+RAM+BATTERY"
};

// Avoid MSVC C4244 warning due to cast of keys
#if defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable : 4244)
#endif
const std::map<u8, std::string> Cartridge::LicenceCodes =
{
    {0x00, "None"},
    {0x01, "Nintendo R&D1"},
    {0x08, "Capcom"},
    {0x13, "Electronic Arts"},
    {0x18, "Hudson Soft"},
    {0x19, "b-ai"},
    {0x20, "kss"},
    {0x22, "pow"},
    {0x24, "PCM Complete"},
    {0x25, "san-x"},
    {0x28, "Kemco Japan"},
    {0x29, "seta"},
    {0x30, "Viacom"},
    {0x31, "Nintendo"},
    {0x32, "Bandai"},
    {0x33, "Ocean/Acclaim"},
    {0x34, "Konami"},
    {0x35, "Hector"},
    {0x37, "Taito"},
    {0x38, "Hudson"},
    {0x39, "Banpresto"},
    {0x41, "Ubi Soft"},
    {0x42, "Atlus"},
    {0x44, "Malibu"},
    {0x46, "angel"},
    {0x47, "Bullet-Proof"},
    {0x49, "irem"},
    {0x50, "Absolute"},
    {0x51, "Acclaim"},
    {0x52, "Activision"},
    {0x53, "American sammy"},
    {0x54, "Konami"},
    {0x55, "Hi tech entertainment"},
    {0x56, "LJN"},
    {0x57, "Matchbox"},
    {0x58, "Mattel"},
    {0x59, "Milton Bradley"},
    {0x60, "Titus"},
    {0x61, "Virgin"},
    {0x64, "LucasArts"},
    {0x67, "Ocean"},
    {0x69, "Electronic Arts"},
    {0x70, "Infogrames"},
    {0x71, "Interplay"},
    {0x72, "Broderbund"},
    {0x73, "sculptured"},
    {0x75, "sci"},
    {0x78, "THQ"},
    {0x79, "Accolade"},
    {0x80, "misawa"},
    {0x83, "lozc"},
    {0x86, "Tokuma Shoten Intermedia"},
    {0x87, "Tsukuda Original"},
    {0x91, "Chunsoft"},
    {0x92, "Video system"},
    {0x93, "Ocean/Acclaim"},
    {0x95, "Varie"},
    {0x96, "Yonezawa/s'pal"},
    {0x97, "Kaneko"},
    {0x99, "Pack in soft"},
    {0xA4, "Konami (Yu-Gi-Oh!)"}
};
#if defined(_MSC_VER)
#pragma warning(pop)
#endif

Cartridge::~Cartridge()
{
    saveRAM();
}

bool Cartridge::loadROM(std::string path)
{
    std::ifstream file(path, std::ios::binary);
    if(!file.is_open())
    {
        Log::print(LogLevel::Error, "Cannot open file with path: ", path);
        return false;
    }

    saveRAM();

    Log::print(LogLevel::Info, "Loading ROM from path: ", path);
    ROMPath = path;

    file.seekg(0, std::ios::end);
    std::streampos fileSize = file.tellg();
    file.seekg(0, std::ios::beg);

    ROMData.resize(fileSize);
    file.read(reinterpret_cast<char*>(ROMData.data()), fileSize);
    file.close();

    header = *reinterpret_cast<CartridgeHeader*>(ROMData.data() + 0x100);
    header.title[15] = '\0';

    mbc = MemoryBankControllerFactory::create(*this);
    if(mbc == nullptr)
    {
        Log::print(LogLevel::Error, "Cartridge type ", getRomTypeName(header.cartridgeType), " is not supported - ROM not loaded.");
        return false;
    }

    Log::print(LogLevel::Debug, "Title       : ", header.title);
    Log::print(LogLevel::Debug, "Type        : ", std::format("{:02X}", header.cartridgeType), " (", getRomTypeName(header.cartridgeType), ")");
    Log::print(LogLevel::Debug, "ROM Size    : ", 32 << header.romSize, " KB");
    Log::print(LogLevel::Debug, "RAM SIZE    : ", std::format("{:02X}", header.ramSize));
    Log::print(LogLevel::Debug, "Licence     : ", std::format("0x{:02X}", header.oldLicenceCode), " (", getLicenceName(header.oldLicenceCode), ")");
    Log::print(LogLevel::Debug, "ROM Version : ", std::format("{:02X}", header.maskRomVersion));

    Log::print(LogLevel::Info, "Checksum    : ", std::format("{:02X}", header.headerChecksum), " (", checkHeaderChecksum() ? "PASSED" : "FAILED", ")");

    loadRAMFromDisk();

    return true;
}

const std::string& Cartridge::getRomPath() const
{
    return ROMPath;
}

const CartridgeHeader& Cartridge::getHeader() const
{
    return header;
}

std::string Cartridge::getRomTypeName(u8 type) const
{
    if(type < RomTypes.size())
        return RomTypes[type];

    return std::string("Unknown type: ") + std::to_string(type);
}

std::string Cartridge::getLicenceName(u8 code) const
{
    if(LicenceCodes.find(code) != LicenceCodes.end())
        return LicenceCodes.at(code);

    return std::string("Unknown licence: ") + std::to_string(code);
}

bool Cartridge::checkHeaderChecksum() const
{
    u16 checksum = 0;
    for(u16 i = 0x0134; i <= 0x014C; i++)
    {
        checksum = checksum - ROMData[i] - 1;
    }

    return checksum & 0xFF;
}

bool Cartridge::saveRAM() const
{
    if(mbc == nullptr || !mbc->hasBattery() || RAMData.empty())
        return false;

    std::string savePath = getSaveFilePath();
    std::ofstream file(savePath, std::ios::binary);
    if(!file.is_open())
    {
        Log::print(LogLevel::Error, "Cannot open save file for writing: ", savePath);
        return false;
    }

    file.write(reinterpret_cast<const char*>(RAMData.data()), RAMData.size());
    Log::print(LogLevel::Info, "Saved battery-backed RAM to: ", savePath);
    return true;
}

std::string Cartridge::getSaveFilePath() const
{
    return std::filesystem::path(ROMPath).replace_extension(".sav").string();
}

void Cartridge::loadRAMFromDisk()
{
    if(!mbc->hasBattery() || RAMData.empty())
        return;

    std::string savePath = getSaveFilePath();
    std::ifstream file(savePath, std::ios::binary);
    if(!file.is_open())
        return;

    file.seekg(0, std::ios::end);
    std::streampos fileSize = file.tellg();
    file.seekg(0, std::ios::beg);

    if(static_cast<size_t>(fileSize) != RAMData.size())
    {
        Log::print(LogLevel::Warning, "Save file size mismatch (expected ", RAMData.size(), " bytes, got ",
            static_cast<u32>(fileSize), ") - ignoring: ", savePath);
        return;
    }

    file.read(reinterpret_cast<char*>(RAMData.data()), fileSize);
    Log::print(LogLevel::Info, "Loaded battery-backed RAM from: ", savePath);
}

u8 Cartridge::read(u16 address) const
{
    return mbc->read(address);
}

void Cartridge::write(u16 address, u8 value)
{
    mbc->write(address, value);
}

void Cartridge::tick()
{
    mbc->tick();
}

void Cartridge::serialize(SaveStateWriter& writer) const
{
    writer.writeVector(RAMData);
    mbc->serialize(writer);
}

void Cartridge::deserialize(SaveStateReader& reader)
{
    std::vector<u8> loadedRAM;
    if(reader.readVector(loadedRAM))
    {
        if(loadedRAM.size() == RAMData.size())
            RAMData = std::move(loadedRAM);
        else
            Log::print(LogLevel::Warning, "Save state RAM size mismatch (expected ", RAMData.size(),
                " bytes, got ", loadedRAM.size(), ") - ignoring RAM contents from save state");
    }

    mbc->deserialize(reader);
}
