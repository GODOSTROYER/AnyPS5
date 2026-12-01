#include "prx/libSceAudiodec.native/include/Api.hpp"
#include "prx/libSceAudiodec/include/Api.hpp"
#include "SceTypes.hpp"
#include "prx/libSceAjm.native/include/Api.hpp"
#include "prx/libSceAjmi/include/InventoryExports.hpp"
#include "prx/libkernel/Pthread/include/Rwlock.hpp"
#include <algorithm>
#include <array>
#include "prx/libc/include/general/VabiMacros.hpp"
#include "tests/ExportLookup.hpp"
#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <limits>
#include <stdexcept>
#include <type_traits>

namespace {

constexpr int ErrorInvalidType = static_cast<int>(0x807F0001u);
constexpr int ErrorArgument = static_cast<int>(0x807F0002u);
constexpr int ErrorInvalidParamSize = static_cast<int>(0x807F0004u);
constexpr int ErrorInvalidBsiInfoSize = static_cast<int>(0x807F0005u);
constexpr int ErrorInvalidAuInfoSize = static_cast<int>(0x807F0006u);
constexpr int ErrorInvalidPcmItemSize = static_cast<int>(0x807F0007u);
constexpr int ErrorInvalidCtrlPointer = static_cast<int>(0x807F0008u);
constexpr int ErrorInvalidParamPointer = static_cast<int>(0x807F0009u);
constexpr int ErrorInvalidBsiInfoPointer = static_cast<int>(0x807F000Au);
constexpr int ErrorInvalidAuInfoPointer = static_cast<int>(0x807F000Bu);
constexpr int ErrorInvalidPcmItemPointer = static_cast<int>(0x807F000Cu);
constexpr int ErrorInvalidAuPointer = static_cast<int>(0x807F000Du);
constexpr int ErrorInvalidPcmPointer = static_cast<int>(0x807F000Eu);
constexpr int ErrorInvalidAuSize = static_cast<int>(0x807F0011u);
constexpr int ErrorInvalidPcmSize = static_cast<int>(0x807F0012u);
constexpr int ErrorInvalidPriority = static_cast<int>(0x807FF000u);
constexpr int ErrorAlreadyRegistered = static_cast<int>(0x80930009u);
constexpr int ErrorInvalidHandle = static_cast<int>(0x807F000Fu);

constexpr std::int32_t PriorityMin = std::numeric_limits<std::int32_t>::min();
constexpr std::int32_t PriorityMax = std::numeric_limits<std::int32_t>::max();

void Require(bool condition, const char* message) {
    if (condition) return;
    std::fprintf(stderr, "GuestAudiodecNative: %s\n", message);
    std::abort();
}

const std::uint8_t Mp3Mono[] = {
    0xFF, 0xFB, 0x14, 0xC4, 0x00, 0x00, 0x03, 0xB0, 0x21, 0x5E, 0xF4, 0x30, 0x80, 0x30, 0x98, 0x88, 0xA9, 0x83, 0x34, 0x70, 0x00, 0x18, 0x89, 0xCB,
    0x20, 0x00, 0x3B, 0xBB, 0xB9, 0x9F, 0xD7, 0x0E, 0x06, 0x06, 0x06, 0x2C, 0x3E, 0xEF, 0x83, 0xE7, 0xF1, 0x00, 0x63, 0x83, 0xFD, 0x4E, 0xFC, 0xFF,
    0x29, 0xE1, 0xF7, 0xD9, 0x87, 0x7E, 0xFF, 0x65, 0x9E, 0x21, 0xAF, 0x46, 0x58, 0xBB, 0x46, 0x58, 0xBA, 0x64, 0x40, 0x21, 0xB2, 0x6C, 0xFA, 0x6C,
    0xF8, 0x42, 0x0E, 0x7C, 0x1E, 0x8F, 0x0D, 0xBF, 0x1B, 0x02, 0xBC, 0x24, 0x0D, 0x37, 0xCA, 0x9D, 0x52, 0xFD, 0x77, 0xE0, 0x16, 0xBA, 0x02, 0x04,
    0xFF, 0xFB, 0x14, 0xC4, 0x03, 0x83, 0xC4, 0xE0, 0x2B, 0x28, 0x1D, 0xE4, 0x80, 0x20, 0x5D, 0x95, 0x60, 0x41, 0x70, 0x16, 0xC8, 0xD3, 0x02, 0x00,
    0x2F, 0x12, 0x02, 0xD0, 0x40, 0x1D, 0x98, 0x4D, 0x06, 0x99, 0x84, 0xF2, 0x68, 0x98, 0xBF, 0x86, 0xD1, 0x84, 0xC8, 0x18, 0x2A, 0xA9, 0x79, 0x50,
    0x85, 0xDE, 0x14, 0x88, 0x9A, 0xF8, 0x44, 0x02, 0xB0, 0x60, 0x62, 0x5E, 0x11, 0xE9, 0xDC, 0x18, 0x65, 0x8F, 0xFF, 0x7F, 0xFC, 0xB3, 0xF8, 0x58,
    0xEF, 0xFF, 0xFF, 0xE1, 0x95, 0xF8, 0x44, 0x02, 0xB0, 0x60, 0x62, 0x5E, 0x11, 0xE9, 0xDC, 0x18, 0x65, 0x8F, 0xFF, 0x7F, 0xFC, 0xB3, 0xF8, 0x58,
};

void CheckDecodeWithPriorityMatchesDecode() {
    Require(sceAudiodecInitLibrary(2) == 0, "InitLibrary MP3");
    AudiodecParamMp3 param{sizeof(param), 1};
    AudiodecMp3Info referenceInfo{};
    referenceInfo.ui_size = sizeof(referenceInfo);
    AudiodecMp3Info priorityInfo = referenceInfo;
    AudiodecCtrl referenceCtrl{&param, &referenceInfo, nullptr, nullptr};
    AudiodecCtrl priorityCtrl{&param, &priorityInfo, nullptr, nullptr};
    const std::int32_t reference = sceAudiodecCreateDecoder(&referenceCtrl, 2);
    const std::int32_t priority = sceAudiodecCreateDecoder(&priorityCtrl, 2);
    Require(reference > 0 && priority > 0 && reference != priority, "two MP3 decoders");
    std::size_t offset = 0;
    int frames = 0;
    while (offset < sizeof(Mp3Mono)) {
        std::array<std::uint8_t, 4608> referencePcm{};
        std::array<std::uint8_t, 4608> priorityPcm{};
        AudiodecAuInfo referenceAu{sizeof(AudiodecAuInfo), const_cast<std::uint8_t*>(Mp3Mono + offset), static_cast<std::uint32_t>(sizeof(Mp3Mono) - offset)};
        AudiodecAuInfo priorityAu = referenceAu;
        AudiodecPcmItem referenceItem{sizeof(AudiodecPcmItem), referencePcm.data(), static_cast<std::uint32_t>(referencePcm.size())};
        AudiodecPcmItem priorityItem{sizeof(AudiodecPcmItem), priorityPcm.data(), static_cast<std::uint32_t>(priorityPcm.size())};
        referenceCtrl.pAuInfo = &referenceAu;
        referenceCtrl.pPcmItem = &referenceItem;
        priorityCtrl.pAuInfo = &priorityAu;
        priorityCtrl.pPcmItem = &priorityItem;
        const int referenceResult = sceAudiodecDecode(reference, &referenceCtrl);
        for (const std::int32_t level : {19, 101, -1, PriorityMin, PriorityMax}) {
            Require(sceAudiodecDecodeWithPriority(static_cast<std::uint32_t>(priority), &priorityCtrl, level) == ErrorInvalidPriority,
                    "DecodeWithPriority checks the priority before decoding");
        }
        const int priorityResult = sceAudiodecDecodeWithPriority(static_cast<std::uint32_t>(priority), &priorityCtrl, 20 + frames * 80);
        Require(referenceResult == 0 && priorityResult == 0, "both decodes succeed");
        Require(referenceAu.ui_au_size == priorityAu.ui_au_size && referenceAu.ui_au_size != 0, "same consumed bytes");
        Require(referenceItem.ui_pcm_size == priorityItem.ui_pcm_size && referenceItem.ui_pcm_size == 1152 * 2, "same PCM size");
        Require(referencePcm == priorityPcm, "same PCM");
        Require(std::memcmp(&referenceInfo, &priorityInfo, sizeof(referenceInfo)) == 0, "same stream info");
        offset += referenceAu.ui_au_size;
        ++frames;
    }
    Require(offset == sizeof(Mp3Mono) && frames == 2, "both frames decoded");
    Require(sceAudiodecDeleteDecoder(reference) == 0 && sceAudiodecDeleteDecoder(priority) == 0, "delete MP3 decoders");
    Require(sceAudiodecTermLibrary(2) == 0, "TermLibrary MP3");
}

void CheckDecoderRelease(void* context, std::uint32_t ajmi, std::uint32_t ajm) {
    for (std::uint32_t codec : {0u, 1u, 2u, 24u, 3u, 4u, 12u, 23u}) {
        const bool native = codec == 0 || codec == 1 || codec == 2 || codec == 24;
        const std::uint32_t owner = native ? ajm : ajmi;
        Require(sceAjmModuleRegister(owner, codec, 0) == 0, "register decoder codec");
        std::uint32_t instance = 0;
        const int created = native ? sceAjmInstanceCreate(owner, codec, 0, &instance) :
                                     sceAjmiInstanceCreate(owner, codec, 0, &instance);
        Require(created == 0 && sceAjmInstanceCodecType(instance) == codec, "live decoder");
        std::uint32_t swapped[] = {ajm, ajmi};
        Require(sceAudiodecDeleteDecoderEx(swapped, instance) == static_cast<int>(0x807f000fu),
                "wrong owner preserves live decoder");
        Require(sceAudiodecDeleteDecoderEx(context, instance) == 0, "delete using selected service");
        Require(sceAjmInstanceDestroy(owner, instance) == static_cast<int>(0x80930003u), "backend released decoder");
        Require(sceAudiodecDeleteDecoderEx(context, instance) == static_cast<int>(0x807f000fu), "map missing instance");
    }
    for (std::uint32_t codec : {6u, 9u, 20u, 25u, 0x3ffffu}) {
        std::uint32_t onlyAjm[] = {0, ajm};
        Require(sceAudiodecDeleteDecoderEx(onlyAjm, codec << 14) == static_cast<int>(0x80930002u),
                "other codec ids select the Ajmi context");
    }
}

}

int main(int argc, char** argv) {
    const char* libraryPath = argc > 1 ? argv[1] : nullptr;
    if (libraryPath != nullptr) {
        struct ExportEntry {
            const char* name;
        };
        const ExportEntry exports[] = {
            {"sceAudiodecClearContextEx"},
            {"sceAudiodecCreateDecoderEx"},
            {"sceAudiodecDecode2"},
            {"sceAudiodecDecode2Ex"},
            {"sceAudiodecDecode2WithPriority"},
            {"sceAudiodecDecode2WithPriorityEx"},
            {"sceAudiodecDecodeEx"},
            {"sceAudiodecDecodeWithPriority"},
            {"sceAudiodecDecodeWithPriorityEx"},
            {"sceAudiodecDeleteDecoderEx"},
            {"sceAudiodecGetContext"},
            {"sceAudiodecInitialize"},
            {"sceAudiodecRegisterCodec"},
            {"sceAudiodecTerminate"},
        };
#ifdef _WIN32
        void* library = LoadLibraryA(libraryPath);
#else
        void* library = dlopen(libraryPath, RTLD_NOW | RTLD_LOCAL);
#endif
        Require(library != nullptr, "failed to load module library");
        for (const auto& entry : exports) {
            Require(LibraryExportsName(library, entry.name), entry.name);
        }
        Require(!LibraryExportsName(library, "sceAudiodecNotExported"), "absent export resolved");
    }

    alignas(8) unsigned char context[64];
    std::memset(context, 0, sizeof(context));

    Require(sceAudiodecGetContext(nullptr) == ErrorArgument, "GetContext null out");
    std::array<unsigned char, 32> reference{};
    Require(sceAudiodecGetContext(reference.data()) == 0, "module context");
    for (unsigned displacement = 0; displacement < 8; ++displacement) {
        alignas(8) std::array<unsigned char, 48> output;
        output.fill(0xa5);
        auto* snapshot = output.data() + displacement;
        Require(sceAudiodecGetContext(snapshot) == 0 && std::memcmp(reference.data(), snapshot, 32) == 0,
                "stable 32-byte snapshot at every alignment");
        Require(std::all_of(output.data(), snapshot, [](auto b) { return b == 0xa5; }) &&
                std::all_of(snapshot + 32, output.data() + output.size(), [](auto b) { return b == 0xa5; }),
                "copy preserves surrounding bytes");
    }
    std::uint32_t moduleAjmi = 0, moduleAjm = 0;
    Require(sceAudiodecGetAjmContext(reference.data(), &moduleAjmi, &moduleAjm) == 0 &&
            moduleAjmi && moduleAjm && moduleAjmi != moduleAjm, "module service ids");
    PthreadRwlock moduleLock = nullptr;
    std::memcpy(&moduleLock, reference.data() + 12, sizeof(moduleLock));
    Require(moduleLock && scePthreadRwlockTryrdlock(&moduleLock) == 0 && scePthreadRwlockUnlock(&moduleLock) == 0,
            "module lock lies at firmware offset");
    Require(std::all_of(reference.begin() + 20, reference.end(), [](auto b) { return b == 0; }),
            "module flags and trailing bytes");
    CheckDecoderRelease(reference.data(), moduleAjmi, moduleAjm);

    alignas(8) std::array<unsigned char, 40> snapshotBuffer{};
    auto* const lockedSnapshot = snapshotBuffer.data() + 4;
    Require(sceAudiodecGetContext(lockedSnapshot) == 0, "snapshot with the module lock in Terminate's lock slot");
    bool snapshotCaught = false;
    try {
        static_cast<void>(sceAudiodecTerminate(lockedSnapshot));
    } catch (const std::runtime_error&) {
        snapshotCaught = true;
    }
    Require(snapshotCaught, "Terminate refuses a snapshot holding the module lock");
    Require(std::memcmp(lockedSnapshot, reference.data(), 32) == 0, "refused Terminate leaves the snapshot intact");
    Require(scePthreadRwlockTryrdlock(&moduleLock) == 0 && scePthreadRwlockUnlock(&moduleLock) == 0,
            "module lock survives a refused Terminate");

    Require(sceAudiodecInitialize(nullptr) == ErrorArgument, "Initialize null context");
    alignas(8) unsigned char fresh[64];
    std::memset(fresh, 0xa5, sizeof(fresh));
    Require(sceAudiodecInitialize(fresh) == 0, "Initialize caller context");
    std::uint32_t freshAjmi = 0, freshAjm = 0;
    Require(sceAudiodecGetAjmContext(fresh, &freshAjmi, &freshAjm) == 0 && freshAjmi && freshAjm &&
            freshAjmi != freshAjm && freshAjmi != moduleAjmi && freshAjm != moduleAjm, "Initialize opens both services");
    auto* freshLock = reinterpret_cast<unsigned char*>((reinterpret_cast<std::uintptr_t>(fresh) + 0xFu) & ~static_cast<std::uintptr_t>(7u));
    PthreadRwlock freshRwlock = nullptr;
    std::memcpy(&freshRwlock, freshLock, sizeof(freshRwlock));
    Require(freshRwlock && scePthreadRwlockTryrdlock(&freshRwlock) == 0 && scePthreadRwlockUnlock(&freshRwlock) == 0,
            "Initialize creates the lock");
    Require(std::all_of(freshLock + 8, freshLock + 16, [](auto b) { return b == 0; }), "Initialize clears both codec flags");
    Require(std::all_of(freshLock + 16, fresh + sizeof(fresh), [](auto b) { return b == 0xa5; }), "Initialize writes nothing past the flags");
    std::array<unsigned char, sizeof(fresh)> beforeTerminate{};
    std::memcpy(beforeTerminate.data(), fresh, sizeof(fresh));
    Require(sceAudiodecTerminate(fresh) == 0, "Terminate caller context");
    Require(scePthreadRwlockDestroy(reinterpret_cast<PthreadRwlock*>(freshLock)) != 0, "Terminate destroys the lock");
    Require(std::memcmp(beforeTerminate.data(), fresh, reinterpret_cast<std::uintptr_t>(freshLock) - reinterpret_cast<std::uintptr_t>(fresh)) == 0 &&
            std::memcmp(beforeTerminate.data() + (freshLock + 8 - fresh), freshLock + 8, static_cast<std::size_t>(fresh + sizeof(fresh) - freshLock - 8)) == 0,
            "Terminate writes nothing outside the lock");
    Require(sceAudiodecInitialize(reinterpret_cast<void*>(0x10)) == static_cast<int>(0x80930005u), "Initialize unwritable context");

    bool termNullCaught = false;
    try {
        static_cast<void>(sceAudiodecTerminate(nullptr));
    } catch (const std::runtime_error&) {
        termNullCaught = true;
    }
    Require(!termNullCaught, "Terminate null context returns before service");
    Require(sceAudiodecTerminate(reinterpret_cast<void*>(0x10)) == ErrorArgument, "Terminate unreadable context");

    Require(sceAudiodecRegisterCodec(nullptr, 1) == ErrorArgument, "RegisterCodec null context");
    for (std::uint32_t invalidType : {0u, 5u, 7u, 8u, 9u, 13u, 100u}) {
        Require(sceAudiodecRegisterCodec(context, invalidType) == ErrorInvalidType, "RegisterCodec invalid type");
    }

    auto* lock = reinterpret_cast<unsigned char*>((reinterpret_cast<std::uintptr_t>(context) + 0xFu) & ~static_cast<std::uintptr_t>(7u));
    std::uint32_t flagVal = 1;
    std::memcpy(lock + 8, &flagVal, sizeof(flagVal));
    Require(sceAudiodecRegisterCodec(context, 11) == ErrorAlreadyRegistered, "RegisterCodec 11 self flag");
    std::memset(lock, 0, 16);
    std::memcpy(lock + 0xC, &flagVal, sizeof(flagVal));
    Require(sceAudiodecRegisterCodec(context, 11) == 0, "RegisterCodec 11 other flag");
    std::memcpy(&flagVal, lock + 8, sizeof(flagVal));
    Require(flagVal == 1, "RegisterCodec 11 flag written");

    std::memset(lock, 0, 16);
    flagVal = 1;
    std::memcpy(lock + 0xC, &flagVal, sizeof(flagVal));
    Require(sceAudiodecRegisterCodec(context, 12) == ErrorAlreadyRegistered, "RegisterCodec 12 self flag");
    std::memset(lock, 0, 16);
    std::memcpy(lock + 8, &flagVal, sizeof(flagVal));
    Require(sceAudiodecRegisterCodec(context, 12) == 0, "RegisterCodec 12 other flag");
    std::memcpy(&flagVal, lock + 0xC, sizeof(flagVal));
    Require(flagVal == 1, "RegisterCodec 12 flag written");

    AudiodecCtrl ctrl{};
    std::uint32_t paramBuffer[8]{};
    std::uint32_t bsiInfoBuffer[16]{};
    AudiodecAuInfo auInfo{};
    AudiodecPcmItem pcmItem{};
    unsigned char auData[64]{};
    unsigned char pcmData[64]{};

    Require(sceAudiodecCreateDecoderEx(nullptr, &ctrl, 1) == ErrorArgument, "CreateDecoderEx null context");
    Require(sceAudiodecCreateDecoderEx(context, nullptr, 1) == ErrorInvalidCtrlPointer, "CreateDecoderEx null ctrl");
    errno = 71;
    Require(sceAudiodecCreateDecoderEx(context, reinterpret_cast<AudiodecCtrl*>(0x10), 1) == ErrorInvalidCtrlPointer && errno == 71, "CreateDecoderEx unreadable ctrl");
    Require(sceAudiodecCreateDecoderEx(context, &ctrl, 1) == ErrorInvalidParamPointer, "CreateDecoderEx null param");
    ctrl.pParam = reinterpret_cast<void*>(0x10);
    ctrl.pBsiInfo = bsiInfoBuffer;
    errno = 71;
    Require(sceAudiodecCreateDecoderEx(context, &ctrl, 1) == ErrorInvalidParamPointer && errno == 71, "CreateDecoderEx unreadable param");
    ctrl.pParam = paramBuffer;
    ctrl.pBsiInfo = nullptr;
    Require(sceAudiodecCreateDecoderEx(context, &ctrl, 1) == ErrorInvalidBsiInfoPointer, "CreateDecoderEx null bsi");
    ctrl.pBsiInfo = reinterpret_cast<void*>(0x10);
    paramBuffer[0] = 0xC;
    errno = 71;
    Require(sceAudiodecCreateDecoderEx(context, &ctrl, 1) == ErrorInvalidBsiInfoPointer && errno == 71, "CreateDecoderEx unreadable bsi");
    ctrl.pBsiInfo = bsiInfoBuffer;
    for (std::uint32_t invalidType : {0u, 5u, 7u, 8u, 9u, 13u, 20u}) {
        Require(sceAudiodecCreateDecoderEx(context, &ctrl, invalidType) == ErrorInvalidType, "CreateDecoderEx invalid type");
    }
    paramBuffer[0] = 8;
    bsiInfoBuffer[0] = 0x24;
    Require(sceAudiodecCreateDecoderEx(context, &ctrl, 1) == ErrorInvalidParamSize, "CreateDecoderEx bad param size");
    paramBuffer[0] = 0xC;
    bsiInfoBuffer[0] = 16;
    Require(sceAudiodecCreateDecoderEx(context, &ctrl, 1) == ErrorInvalidBsiInfoSize, "CreateDecoderEx bad bsi size");

    Require(sceAudiodecDeleteDecoderEx(nullptr, 1) == ErrorArgument, "DeleteDecoderEx null context");
    Require(sceAudiodecClearContextEx(nullptr, 1) == ErrorArgument, "ClearContextEx null context");

    auto testDecodeChecks = [&](auto decodeFn, auto isExTag, auto hasPriorityTag, auto decodesOnHostTag) {
        constexpr bool isEx = decltype(isExTag)::value;
        constexpr bool hasPriority = decltype(hasPriorityTag)::value;

        AudiodecCtrl c{};
        std::uint32_t pBuf[8]{};
        std::uint32_t bBuf[16]{};
        AudiodecAuInfo au{};
        AudiodecPcmItem pcm{};
        unsigned char aData[32]{};
        unsigned char pData[32]{};

        auto call = [&](AudiodecCtrl* targetCtrl, std::int32_t priority = 40) {
            if constexpr (isEx && hasPriority) {
                return decodeFn(context, 1u, targetCtrl, priority);
            } else if constexpr (isEx && !hasPriority) {
                return decodeFn(context, 1u, targetCtrl);
            } else if constexpr (!isEx && hasPriority) {
                return decodeFn(1u, targetCtrl, priority);
            } else {
                return decodeFn(1u, targetCtrl);
            }
        };

        if constexpr (isEx) {
            if constexpr (hasPriority) {
                Require(decodeFn(nullptr, 1u, &c, 40) == ErrorArgument, "Decode null context");
            } else {
                Require(decodeFn(nullptr, 1u, &c) == ErrorArgument, "Decode null context");
            }
        }
        Require(call(nullptr) == ErrorInvalidCtrlPointer, "Decode null ctrl");
        Require(call(&c) == ErrorInvalidParamPointer, "Decode null pParam");
        c.pParam = pBuf;
        Require(call(&c) == ErrorInvalidBsiInfoPointer, "Decode null pBsiInfo");
        c.pBsiInfo = bBuf;
        Require(call(&c) == ErrorInvalidAuInfoPointer, "Decode null pAuInfo");
        c.pAuInfo = &au;
        Require(call(&c) == ErrorInvalidAuPointer, "Decode null p_au_addr");
        au.p_au_addr = aData;
        Require(call(&c) == ErrorInvalidPcmItemPointer, "Decode null pPcmItem");
        c.pPcmItem = &pcm;
        Require(call(&c) == ErrorInvalidPcmPointer, "Decode null p_pcm_addr");
        pcm.p_pcm_addr = pData;

        au.ui_au_size = 0;
        pcm.ui_pcm_size = 100;
        Require(call(&c) == ErrorInvalidAuSize, "Decode zero au size");
        au.ui_au_size = 0xFFFFFFFFu;
        Require(call(&c) == ErrorInvalidAuSize, "Decode max au size");
        au.ui_au_size = 100;

        pcm.ui_pcm_size = 0;
        Require(call(&c) == ErrorInvalidPcmSize, "Decode zero pcm size");
        pcm.ui_pcm_size = 0xFFFFFFFFu;
        Require(call(&c) == ErrorInvalidPcmSize, "Decode max pcm size");
        pcm.ui_pcm_size = 100;

        au.ui_size = 0x10;
        pcm.ui_size = 0x18;
        Require(call(&c) == ErrorInvalidAuInfoSize, "Decode bad au ui_size");
        au.ui_size = 0x18;

        pcm.ui_size = 0x14;
        Require(call(&c) == ErrorInvalidPcmItemSize, "Decode bad pcm ui_size");
        pcm.ui_size = 0x18;

        if constexpr (hasPriority) {
            Require(call(&c, 19) == ErrorInvalidPriority, "Decode priority 19");
            Require(call(&c, 101) == ErrorInvalidPriority, "Decode priority 101");
            Require(call(&c, -1) == ErrorInvalidPriority, "Decode priority -1");
            Require(call(&c, PriorityMin) == ErrorInvalidPriority, "Decode priority INT32_MIN");
            Require(call(&c, PriorityMax) == ErrorInvalidPriority, "Decode priority INT32_MAX");
        }

        if constexpr (decltype(decodesOnHostTag)::value) {
            Require(call(&c) == ErrorInvalidHandle, "Decode unknown handle");
        } else {
            bool caught = false;
            try {
                call(&c);
            } catch (const std::runtime_error&) {
                caught = true;
            }
            Require(caught, "Decode reached unimplemented Ajm service");
        }
    };

    testDecodeChecks(sceAudiodecDecode2, std::false_type{}, std::false_type{}, std::false_type{});
    testDecodeChecks(sceAudiodecDecode2Ex, std::true_type{}, std::false_type{}, std::false_type{});
    testDecodeChecks(sceAudiodecDecode2WithPriority, std::false_type{}, std::true_type{}, std::false_type{});
    testDecodeChecks(sceAudiodecDecode2WithPriorityEx, std::true_type{}, std::true_type{}, std::false_type{});
    testDecodeChecks(sceAudiodecDecodeEx, std::true_type{}, std::false_type{}, std::false_type{});
    testDecodeChecks(sceAudiodecDecodeWithPriority, std::false_type{}, std::true_type{}, std::true_type{});
    testDecodeChecks(sceAudiodecDecodeWithPriorityEx, std::true_type{}, std::true_type{}, std::false_type{});

    bool clearCaught = false;
    try {
        sceAudiodecClearContextEx(context, 1);
    } catch (const std::runtime_error&) {
        clearCaught = true;
    }
    Require(clearCaught, "ClearContextEx reaches service");

    std::uint32_t noServices[2]{};
    Require(sceAudiodecDeleteDecoderEx(noServices, 1) == static_cast<int>(0x80930002u), "propagate invalid service context");

    paramBuffer[0] = 0xC;
    bsiInfoBuffer[0] = 0x24;
    bool createCaught = false;
    try {
        sceAudiodecCreateDecoderEx(context, &ctrl, 1);
    } catch (const std::runtime_error&) {
        createCaught = true;
    }
    Require(createCaught, "CreateDecoderEx reaches service");

    std::memset(lock, 0, 16);
    Require(sceAudiodecRegisterCodec(context, 1) == 0, "RegisterCodec succeeds");
    Require(sceAudiodecUnregisterCodec(context, 1) == 0, "UnregisterCodec succeeds");

    CheckDecodeWithPriorityMatchesDecode();

    std::puts("libSceAudiodec.native tests passed");
    return 0;
}
