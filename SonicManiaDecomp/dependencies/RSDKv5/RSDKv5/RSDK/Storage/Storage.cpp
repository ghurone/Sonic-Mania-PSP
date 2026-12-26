#include "RSDK/Core/RetroEngine.hpp"

using namespace RSDK;

#if RETRO_REV0U
#include "Legacy/UserStorageLegacy.cpp"
#endif

// Macro to access the header variables of a block of memory.
// Note that this is pointless if the pointer is already pointing directly at the header rather than the memory after it.
#define HEADER(memory, header_value) memory[-HEADER_SIZE + header_value]

// Every block of allocated memory is prefixed with a header that consists of the following four longwords.
enum {
    // Whether the block of memory is actually allocated or not.
    HEADER_ACTIVE,
    // Which 'data set' this block of memory belongs to.
    HEADER_SET_ID,
    // The offset in the buffer which the block of memory begins at.
    HEADER_DATA_OFFSET,
    // How long the block of memory is (measured in 'uint32's).
    HEADER_DATA_LENGTH,
    // This is not part of the header: it's just a bit of enum magic to calculate the size of the header.
    HEADER_SIZE
};

DataStorage RSDK::dataStorage[DATASET_MAX];
#if RETRO_PLATFORM == RETRO_PSP
uint32 RSDK::pspStoragePeak[DATASET_MAX]; // highest usedStorage seen (words), for the load report
#if PSP_MEM_SAVING
#include <pspsuspend.h>
static uint8 *pspVolatileMem = NULL; // the volatile memory partition, when it holds the sfx and temporary pools
int32 RSDK::pspLowMemory     = 0;    // the game got 24MB: the low-memory pools are in use (InitStorage)
#endif
#endif

bool32 RSDK::InitStorage()
{
    // Storage limits.
#if RETRO_PLATFORM == RETRO_PSP
    dataStorage[DATASET_STG].storageLimit = PSP_STG_KB * 1024;
    // With the ATRAC3 music (Music/, see Audio.cpp) tracks stream through a small buffer instead of being loaded whole:
    // the pool only keeps the stream channel's buffer and room for a small OGG, the rest goes back to the heap.
    int32 musKB = PSP_MUS_KB;
    SceUID musicDir = sceIoDopen("Music");
    if (musicDir >= 0) {
        sceIoDclose(musicDir);
        musKB = PSP_MUS_STREAM_KB;
    }
    SceUID pspPack = sceIoOpen("Data.psp", PSP_O_RDONLY, 0); // its music is ATRAC3 too
    if (pspPack >= 0) {
        sceIoClose(pspPack);
        musKB = PSP_MUS_STREAM_KB;
    }
    dataStorage[DATASET_MUS].storageLimit = musKB * 1024;
    dataStorage[DATASET_SFX].storageLimit = PSP_SFX_KB * 1024;
    dataStorage[DATASET_STR].storageLimit = PSP_STR_KB * 1024;
    dataStorage[DATASET_TMP].storageLimit = PSP_TMP_KB * 1024;
#else
    dataStorage[DATASET_STG].storageLimit = 24 * 1024 * 1024; // 24MB
    dataStorage[DATASET_MUS].storageLimit = 8 * 1024 * 1024;  //  8MB
    dataStorage[DATASET_SFX].storageLimit = 32 * 1024 * 1024; // 32MB
    dataStorage[DATASET_STR].storageLimit = 2 * 1024 * 1024;  //  2MB
    dataStorage[DATASET_TMP].storageLimit = 8 * 1024 * 1024;  //  8MB
#endif

#if RETRO_PLATFORM == RETRO_PSP && PSP_MEM_SAVING
    // How much memory this PSP gives the game decides the pool sizes (one EBOOT for every model): the heap is measured
    // in 64KB steps. With room for the full pools (and some to spare) they are used as they are. Otherwise (24MB: the
    // PSP-1000, or a later model without the CFW's extra memory) the stage pool shrinks to what is left, and the sound
    // effect cache and the temporary pool move to the volatile memory partition (4MB on every model; nothing else here
    // uses it - no system dialogs). The temporary pool takes whatever the sound effects leave there.
    {
        static void *probe[1024];
        uint32 needKB = (dataStorage[DATASET_STG].storageLimit + dataStorage[DATASET_MUS].storageLimit + dataStorage[DATASET_SFX].storageLimit
                         + dataStorage[DATASET_STR].storageLimit + dataStorage[DATASET_TMP].storageLimit)
                            / 1024
                        + PSP_HEAP_SPARE_KB;
        uint32 n = 0;
        while (n < 1024 && n * 64 < needKB && (probe[n] = malloc(65536 - 16))) ++n;
        for (uint32 i = 0; i < n; ++i) free(probe[i]);
        pspLowMemory = n * 64 < needKB;

        if (pspLowMemory) {
            dataStorage[DATASET_STG].storageLimit = PSP_LOW_STG_KB * 1024;
            dataStorage[DATASET_SFX].storageLimit = PSP_LOW_SFX_KB * 1024;

            void *volatileMem = NULL;
            int volatileSize  = 0;
            uint32 sfxBytes   = dataStorage[DATASET_SFX].storageLimit;
            if (sceKernelVolatileMemTryLock(0, &volatileMem, &volatileSize) == 0 && volatileMem
                && (uint32)volatileSize > sfxBytes + (1u << 20)) {
                pspVolatileMem                        = (uint8 *)volatileMem;
                dataStorage[DATASET_TMP].storageLimit = (uint32)volatileSize - sfxBytes;
            }
            PrintLog(PRINT_NORMAL, "PSP memory: %u KB of heap (under %u KB): low-memory pools, volatile memory %p (%d KB) %s", n * 64, needKB,
                     volatileMem, volatileSize >> 10, pspVolatileMem ? "holds the sfx cache and temporary pool" : "unavailable");
        }
        else {
            PrintLog(PRINT_NORMAL, "PSP memory: at least %u KB of heap: full pools", needKB);
        }
    }
#endif

    for (int32 s = 0; s < DATASET_MAX; ++s) {
        dataStorage[s].usedStorage = 0;
        dataStorage[s].entryCount  = 0;
        dataStorage[s].clearCount  = 0;
#if RETRO_PLATFORM == RETRO_PSP && PSP_MEM_SAVING
        if (pspVolatileMem && (s == DATASET_SFX || s == DATASET_TMP)) {
            dataStorage[s].memoryTable =
                (uint32 *)(s == DATASET_SFX ? pspVolatileMem : pspVolatileMem + dataStorage[DATASET_SFX].storageLimit);
            continue;
        }
#endif
        dataStorage[s].memoryTable = (uint32 *)malloc(dataStorage[s].storageLimit);

        if (dataStorage[s].memoryTable == NULL)
            return false;
    }

#if RETRO_PLATFORM == RETRO_PSP
#if PSP_MEM_SAVING
    PrintLog(PRINT_NORMAL, "PSP storage: stg=%dKB mus=%dKB sfx=%dKB str=%dKB tmp=%dKB, free after pools: %u KB (largest block %u KB)",
             (int32)(dataStorage[DATASET_STG].storageLimit >> 10), (int32)(dataStorage[DATASET_MUS].storageLimit >> 10),
             (int32)(dataStorage[DATASET_SFX].storageLimit >> 10), (int32)(dataStorage[DATASET_STR].storageLimit >> 10),
             (int32)(dataStorage[DATASET_TMP].storageLimit >> 10), (uint32)(sceKernelTotalFreeMemSize() / 1024),
             (uint32)(sceKernelMaxFreeMemSize() / 1024));
#else
    PrintLog(PRINT_NORMAL, "PSP storage: stg=%dKB mus=%dKB sfx=%dKB str=%dKB tmp=%dKB, free after pools: %u KB (largest block %u KB)", PSP_STG_KB,
             (int32)(dataStorage[DATASET_MUS].storageLimit >> 10), PSP_SFX_KB, PSP_STR_KB, PSP_TMP_KB, (uint32)(sceKernelTotalFreeMemSize() / 1024),
             (uint32)(sceKernelMaxFreeMemSize() / 1024));
#endif
#endif

    return true;
}

#if RETRO_PLATFORM == RETRO_PSP && PSP_MEM_SAVING
// Sleep mode with the low-memory pools (see PSPPowerCallback): at the top of a frame, nothing is being loaded and no
// sound effect is read from the cache; it is all given up, the partition unlocked so the PSP can sleep, and taken back
// once it has resumed. What it held is gone: the sound effects are read again when played, the temporary pool (only
// scratch space between frames) starts empty.
extern volatile int pspSuspendPending, pspResumeCount;
void PSPSfxReleaseForSleep();
void PSPSfxResumeAfterSleep();
namespace RSDK { namespace SKU { bool32 PSPUserFilesPending(); } }
using RSDK::SKU::PSPUserFilesPending;
void RSDK::PSPVolatileSafePoint()
{
    if (!pspSuspendPending)
        return;
    if (!pspVolatileMem) {
        pspSuspendPending = 0;
        return;
    }
    if (PSPUserFilesPending()) // a save or load keeps its buffer in the temporary pool for a few frames: sleep after it
        return;
    int32 seen = pspResumeCount;
    PSPSfxReleaseForSleep();
    sceKernelVolatileMemUnlock(0);
    PrintLog(PRINT_NORMAL, "PSP sleep: volatile memory given back");

    // (asleep, this thread stops; if the PSP doesn't sleep after all, the memory is taken back after a while)
    SceInt64 start = sceKernelGetSystemTimeWide();
    while (pspResumeCount == seen && sceKernelGetSystemTimeWide() - start < 10 * 1000 * 1000)
        sceKernelDelayThread(10 * 1000);
    pspSuspendPending = 0;

    void *mem = NULL;
    int size  = 0;
    int ret   = sceKernelVolatileMemLock(0, &mem, &size); // (waits until the PSP is done with it)
    PrintLog(PRINT_NORMAL, "PSP resume: volatile memory %p (%d KB) %s", mem, size >> 10,
             ret == 0 && mem == pspVolatileMem ? "taken back" : "NOT THE SAME: the pools there are lost");

    // the temporary pool starts over: whatever still pointed into it is cleared (as after RemoveStorageEntry)
    DataStorage *tmp = &dataStorage[DATASET_TMP];
    for (uint32 e = 0; e < tmp->entryCount; ++e) {
        if (tmp->dataEntries[e] && *tmp->dataEntries[e] == tmp->storageEntries[e])
            *tmp->dataEntries[e] = NULL;
        tmp->dataEntries[e] = NULL;
    }
    tmp->usedStorage = 0;
    tmp->entryCount  = 0;
    tmp->clearCount  = 0;
    PSPSfxResumeAfterSleep();
    PSPReloadLentSheets(); // (their memory, lent by the sfx cache, was overwritten too)
}
#endif

void RSDK::ReleaseStorage()
{
    for (int32 s = 0; s < DATASET_MAX; ++s) {
#if RETRO_PLATFORM == RETRO_PSP && PSP_MEM_SAVING
        if (pspVolatileMem && (s == DATASET_SFX || s == DATASET_TMP)) {
            if (s == DATASET_TMP) {
                sceKernelVolatileMemUnlock(0);
                pspVolatileMem = NULL;
            }
        }
        else
#endif
        if (dataStorage[s].memoryTable != NULL)
            free(dataStorage[s].memoryTable);

        dataStorage[s].usedStorage = 0;
        dataStorage[s].entryCount  = 0;
        dataStorage[s].clearCount  = 0;
    }

    // this code isn't in steam executable, since it omits the "load datapack into memory" feature.
    // I don't think it's in the console versions either, but this never seems to be freed in those versions.
    // so, I figured doing it here would be the neatest.
#if !RETRO_USE_ORIGINAL_CODE
    for (int32 p = 0; p < dataPackCount; ++p) {
        if (dataPacks[p].fileBuffer)
            free(dataPacks[p].fileBuffer);

        dataPacks[p].fileBuffer = NULL;
    }
#endif
}

void RSDK::AllocateStorage(void **dataPtr, uint32 size, StorageDataSets dataSet, bool32 clear)
{
    uint32 **data = (uint32 **)dataPtr;
    *data         = NULL;

    if ((uint32)dataSet < DATASET_MAX) {
        // Align allocation to prevent unaligned memory accesses later on.
        const uint32 size_aligned = size & -(int32)sizeof(void *);

        if (size_aligned < size)
            size = size_aligned + sizeof(void *);

        if (dataStorage[dataSet].entryCount < STORAGE_ENTRY_COUNT) {
            DataStorage *storage = &dataStorage[dataSet];

#if !RETRO_USE_ORIGINAL_CODE
            // Bug: The original release never takes into account the size of the header when checking if there's enough storage left.
            // Omitting this will overflow the memory pool when (storageLimit - usedStorage + size) < header size (16 bytes here).
            if (storage->usedStorage * sizeof(uint32) + size + (HEADER_SIZE * sizeof(uint32)) < storage->storageLimit) {
#else
            if (storage->usedStorage * sizeof(uint32) + size < storage->storageLimit) {
#endif
                // HEADER_ACTIVE
                storage->memoryTable[storage->usedStorage] = true;
                ++storage->usedStorage;

                // HEADER_SET_ID
                storage->memoryTable[storage->usedStorage] = dataSet;
                ++storage->usedStorage;

                // HEADER_DATA_OFFSET
                storage->memoryTable[storage->usedStorage] = storage->usedStorage + HEADER_SIZE - HEADER_DATA_OFFSET;
                ++storage->usedStorage;

                // HEADER_DATA_LENGTH
                storage->memoryTable[storage->usedStorage] = size;
                ++storage->usedStorage;

                *data = &storage->memoryTable[storage->usedStorage];
                storage->usedStorage += size / sizeof(uint32);

                dataStorage[dataSet].dataEntries[storage->entryCount]    = data;
                dataStorage[dataSet].storageEntries[storage->entryCount] = *data;

                ++storage->entryCount;
            }
            else {
                // We've run out of room, so perform defragmentation and garbage-collection.
#if RETRO_PLATFORM == RETRO_PSP
                // (blocks move: raw pointers into them taken earlier, like a static animator's frames, go stale)
                if (dataSet == DATASET_STG || dataSet == DATASET_STR)
                    PrintLog(PRINT_NORMAL, "PSP dbg %s storage full (%u KB used, %u more wanted): collected and moved",
                             dataSet == DATASET_STG ? "stage" : "string", (storage->usedStorage * (uint32)sizeof(uint32)) >> 10, size >> 10);
#endif
                DefragmentAndGarbageCollectStorage(dataSet);

                // If there is now room, then perform allocation.
                // Yes, this really is a massive chunk of duplicate code.
#if !RETRO_USE_ORIGINAL_CODE
                if (storage->usedStorage * sizeof(uint32) + size + (HEADER_SIZE * sizeof(uint32)) < storage->storageLimit) {
#else
                if (storage->usedStorage * sizeof(uint32) + size < storage->storageLimit) {
#endif
                    // HEADER_ACTIVE
                    storage->memoryTable[storage->usedStorage] = true;
                    ++storage->usedStorage;

                    // HEADER_SET_ID
                    storage->memoryTable[storage->usedStorage] = dataSet;
                    ++storage->usedStorage;

                    // HEADER_DATA_OFFSET
                    storage->memoryTable[storage->usedStorage] = storage->usedStorage + HEADER_SIZE - HEADER_DATA_OFFSET;
                    ++storage->usedStorage;

                    // HEADER_DATA_LENGTH
                    storage->memoryTable[storage->usedStorage] = size;
                    ++storage->usedStorage;

                    *data = &storage->memoryTable[storage->usedStorage];
                    storage->usedStorage += size / sizeof(uint32);

                    dataStorage[dataSet].dataEntries[storage->entryCount]    = data;
                    dataStorage[dataSet].storageEntries[storage->entryCount] = *data;

                    ++storage->entryCount;
                }
            }

#if RETRO_PLATFORM == RETRO_PSP
            if (!*data)
                PrintLog(PRINT_NORMAL, "PSP OUT OF MEMORY: dataset %d needs %u bytes, %u of %u KB used", dataSet, size,
                         storage->usedStorage / 256, storage->storageLimit >> 10);
            if (storage->usedStorage > pspStoragePeak[dataSet])
                pspStoragePeak[dataSet] = storage->usedStorage;
#endif
            // If there are too many storage entries, then perform garbage collection.
            if (storage->entryCount >= STORAGE_ENTRY_COUNT)
                GarbageCollectStorage(dataSet);

            // Clear the allocated memory if requested.
            if (*data != NULL && clear == (bool32)true)
                memset(*data, 0, size);
        }
    }
}

void RSDK::RemoveStorageEntry(void **dataPtr)
{
    if (dataPtr != NULL && *dataPtr != NULL) {
        uint32 *data = *(uint32 **)dataPtr;

        uint32 set = HEADER(data, HEADER_SET_ID);
        for (int32 e = 0; e < dataStorage[set].entryCount; ++e) {
#if !RETRO_USE_ORIGINAL_CODE
            // make sure dataEntries[e] isn't null. If it is null by some ungodly chance then it was prolly already freed or something idk
            if (dataStorage[HEADER(data, HEADER_SET_ID)].dataEntries[e] && *dataPtr == *dataStorage[HEADER(data, HEADER_SET_ID)].dataEntries[e]) {
                *dataStorage[HEADER(data, HEADER_SET_ID)].dataEntries[e] = NULL;
                dataStorage[HEADER(data, HEADER_SET_ID)].dataEntries[e]  = NULL;
            }
#else
            if (*dataPtr == *dataStorage[HEADER(data, HEADER_SET_ID)].dataEntries[e]) {
                *dataStorage[HEADER(data, HEADER_SET_ID)].dataEntries[e] = NULL;
                dataStorage[HEADER(data, HEADER_SET_ID)].dataEntries[e]  = NULL;
            }
#endif

            set = HEADER(data, HEADER_SET_ID);
        }

        uint32 newEntryCount = 0;
        set                  = HEADER(data, HEADER_SET_ID);
        for (uint32 entryID = 0; entryID < dataStorage[set].entryCount; ++entryID) {
            if (dataStorage[HEADER(data, HEADER_SET_ID)].dataEntries[entryID]) {
                if (entryID != newEntryCount) {
                    dataStorage[HEADER(data, HEADER_SET_ID)].dataEntries[newEntryCount] =
                        dataStorage[HEADER(data, HEADER_SET_ID)].dataEntries[entryID];
                    dataStorage[HEADER(data, HEADER_SET_ID)].dataEntries[entryID] = NULL;
                    dataStorage[HEADER(data, HEADER_SET_ID)].storageEntries[newEntryCount] =
                        dataStorage[HEADER(data, HEADER_SET_ID)].storageEntries[entryID];
                    dataStorage[HEADER(data, HEADER_SET_ID)].storageEntries[entryID] = NULL;
                }

                ++newEntryCount;
            }

            set = HEADER(data, HEADER_SET_ID);
        }

        dataStorage[HEADER(data, HEADER_SET_ID)].entryCount = newEntryCount;

        for (uint32 e = newEntryCount; e < STORAGE_ENTRY_COUNT; ++e) {
            dataStorage[HEADER(data, HEADER_SET_ID)].dataEntries[e]    = NULL;
            dataStorage[HEADER(data, HEADER_SET_ID)].storageEntries[e] = NULL;
        }

        HEADER(data, HEADER_ACTIVE) = false;
    }
}

// This defragments the storage, leaving all empty space at the end.
void RSDK::DefragmentAndGarbageCollectStorage(StorageDataSets set)
{
#if RETRO_PLATFORM == RETRO_PSP
    PSPLoadTimer loadTimer(PSPLOAD_DEFRAG);
    PSPWaitDisplayList(); // (the GE may still be drawing the last frame, from sheets and models about to move)
#endif
    uint32 processedStorage = 0;
    uint32 unusedStorage    = 0;

    uint32 *defragmentDestination = dataStorage[set].memoryTable;
    uint32 *currentHeader         = dataStorage[set].memoryTable;

    ++dataStorage[set].clearCount;

    // Perform garbage-collection. This deallocates all memory allocations that are no longer being used.
    GarbageCollectStorage(set);

    // This performs defragmentation. It works by removing 'gaps' between the various blocks of allocated memory,
    // grouping them all together at the start of the buffer while all the empty space goes at the end.
    // Avoiding fragmentation is important, as fragmentation can cause allocations to fail despite there being
    // enough free memory because that free memory isn't contiguous.
    while (processedStorage < dataStorage[set].usedStorage) {
        uint32 *dataPtr = &dataStorage[set].memoryTable[currentHeader[HEADER_DATA_OFFSET]];
        uint32 size     = (currentHeader[HEADER_DATA_LENGTH] / sizeof(uint32)) + HEADER_SIZE;

        // Check if this block of memory is currently allocated.
        currentHeader[HEADER_ACTIVE] = false;

        for (int32 e = 0; e < dataStorage[set].entryCount; ++e)
            if (dataPtr == dataStorage[set].storageEntries[e])
                currentHeader[HEADER_ACTIVE] = true;

        if (currentHeader[HEADER_ACTIVE]) {
            // This memory is being used.
            processedStorage += size;

            if (currentHeader > defragmentDestination) {
                // This memory has a gap before it, so move it backwards into that free space.
                for (uint32 i = 0; i < size; ++i) *defragmentDestination++ = *currentHeader++;
            }
            else {
                // This memory doesn't have a gap before it, so we don't need to move it - just skip it instead.
                defragmentDestination += size;
                currentHeader += size;
            }
        }
        else {
            // This memory is not being used, so skip it.
            currentHeader += size;
            processedStorage += size;
            unusedStorage += size;
        }
    }

    // If defragmentation occurred, then we need to update every single
    // pointer to allocated memory to point to their new locations in the buffer.
    if (unusedStorage != 0) {
        dataStorage[set].usedStorage -= unusedStorage;

        uint32 *currentHeader = dataStorage[set].memoryTable;

        uint32 dataOffset = 0;
        while (dataOffset < dataStorage[set].usedStorage) {
            uint32 *dataPtr = &dataStorage[set].memoryTable[currentHeader[HEADER_DATA_OFFSET]];
            uint32 size     = (currentHeader[HEADER_DATA_LENGTH] / sizeof(uint32)) + HEADER_SIZE; // size (in int32s)

            // Find every single pointer to this memory allocation and update them with its new address.
            for (int32 c = 0; c < dataStorage[set].entryCount; ++c)

#if !RETRO_USE_ORIGINAL_CODE
                // make sure dataEntries[e] isn't null. If it is null by some ungodly chance then it was prolly already freed or something idk
                if (dataPtr == dataStorage[set].storageEntries[c] && dataStorage[set].dataEntries[c])
                    dataStorage[set].storageEntries[c] = *dataStorage[set].dataEntries[c] = currentHeader + HEADER_SIZE;
#else
                if (dataPtr == dataStorage[set].storageEntries[c])
                    dataStorage[set].storageEntries[c] = *dataStorage[set].dataEntries[c] = currentHeader + HEADER_SIZE;
#endif


            // Update the offset in the allocation's header too.
            currentHeader[HEADER_DATA_OFFSET] = dataOffset + HEADER_SIZE;

            // Advance to the next memory allocation.
            currentHeader += size;
            dataOffset += size;
        }
    }
}

void RSDK::CopyStorage(uint32 **src, uint32 **dst)
{
    if (dst != NULL) {
        uint32 *dstPtr = *dst;
        *src           = *dst;

        if (dataStorage[HEADER(dstPtr, HEADER_SET_ID)].entryCount < STORAGE_ENTRY_COUNT) {
            dataStorage[HEADER(dstPtr, HEADER_SET_ID)].dataEntries[dataStorage[HEADER(dstPtr, HEADER_SET_ID)].entryCount]    = src;
            dataStorage[HEADER(dstPtr, HEADER_SET_ID)].storageEntries[dataStorage[HEADER(dstPtr, HEADER_SET_ID)].entryCount] = *src;

            ++dataStorage[HEADER(dstPtr, HEADER_SET_ID)].entryCount;

            if (dataStorage[HEADER(dstPtr, HEADER_SET_ID)].entryCount >= STORAGE_ENTRY_COUNT)
                GarbageCollectStorage((StorageDataSets)HEADER(dstPtr, HEADER_SET_ID));
        }
    }
}

void RSDK::GarbageCollectStorage(StorageDataSets set)
{
    if ((uint32)set < DATASET_MAX) {
        for (uint32 e = 0; e < dataStorage[set].entryCount; ++e) {
            // So what's happening here is the engine is checking to see if the storage entry
            // (which is the pointer to the "memoryTable" offset that is allocated for this entry)
            // matches what the actual variable that allocated the storage is currently pointing to.
            // if they don't match, the storage entry is considered invalid and marked for removal.

            if (dataStorage[set].dataEntries[e] != NULL && *dataStorage[set].dataEntries[e] != dataStorage[set].storageEntries[e])
                dataStorage[set].dataEntries[e] = NULL;
        }

        uint32 newEntryCount = 0;
        for (uint32 entryID = 0; entryID < dataStorage[set].entryCount; ++entryID) {
            if (dataStorage[set].dataEntries[entryID]) {
                if (entryID != newEntryCount) {
                    dataStorage[set].dataEntries[newEntryCount]    = dataStorage[set].dataEntries[entryID];
                    dataStorage[set].dataEntries[entryID]          = NULL;
                    dataStorage[set].storageEntries[newEntryCount] = dataStorage[set].storageEntries[entryID];
                    dataStorage[set].storageEntries[entryID]       = NULL;
                }

                ++newEntryCount;
            }
        }
        dataStorage[set].entryCount = newEntryCount;

        for (int32 e = dataStorage[set].entryCount; e < STORAGE_ENTRY_COUNT; ++e) {
            dataStorage[set].dataEntries[e]    = NULL;
            dataStorage[set].storageEntries[e] = NULL;
        }
    }
}
