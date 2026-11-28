// The engine library at 0x101b2000: tracked allocator, file buffers, movie player, Packs.dll loader and the
// constructor/destructor of an unused slot array.

#include <stdlib.h>
#include <string.h>
#include <windows.h>

#include "engine_library.h"

// 0x101b2040 (Mem_Free, installed as DAT_11b1ba40). Forgets the tracker slot that holds `block` (if any) and frees it.
extern "C" void FUN_101b2040(void *block)
{
    int slot = 0;
    while (slot < ALLOCATION_SLOT_COUNT && DAT_11b07938[slot] != block)
        slot++;
    if (slot != ALLOCATION_SLOT_COUNT)
        DAT_11b07938[slot] = 0;
    free(block);
}

// 0x101b20e0 (Mem_Alloc, installed as DAT_11b0b938). Allocates `size` bytes (refused when 0 or above the limit),
// records the block in the first free tracker slot (the last slot when all are taken) and keeps the first 15
// characters of `tag` beside it. Returns 0 on refusal.
extern "C" void *FUN_101b20e0(int size, const char *tag)
{
    if ((unsigned int)size > ALLOCATION_SIZE_LIMIT)
        return 0;
    if (size == 0)
        return 0;
    int slot = 0;
    while (slot < ALLOCATION_SLOT_COUNT && DAT_11b07938[slot] != 0)
        slot++;
    if (slot == ALLOCATION_SLOT_COUNT)
        slot = ALLOCATION_SLOT_COUNT - 1;
    strncpy(DAT_11b0ba40[slot], tag, ALLOCATION_TAG_LENGTH);
    DAT_11b07938[slot] = malloc(size);
    return DAT_11b07938[slot];
}

// 0x101b21c0 (called by engine shutdown/start-up, FUN_1013e6d0): empties the allocation tracker and its tags,
// names untracked memory "Unknown", clears the engine's callback slots and installs the engine's own
// copy / allocate / free functions in the pointers every loader calls through. Returns 1.
extern "C" int FUN_101b21c0(void)
{
    for (int slot = 0; slot < ALLOCATION_SLOT_COUNT; slot++)
    {
        DAT_11b07938[slot] = 0;
        DAT_11b0ba40[slot][0] = 0;
    }
    DAT_11b07530 = FUN_101b55d0;
    DAT_11b0b938 = FUN_101b20e0;
    DAT_11b1ba40 = FUN_101b2040;
    char unknownTag[8];
    strcpy(unknownTag, "Unknown");
    memcpy(DAT_11b1ba48, unknownTag, sizeof(unknownTag));
    DAT_11b07538 = 0;
    DAT_11b0753c = 0;
    DAT_11b07540 = 0;
    DAT_11b07544 = 0;
    DAT_11b07548 = 0;
    DAT_11b0b940 = 0;
    return 1;
}

// 0x101b2260. Allocates the two 2 MB buffers GameFile reads packed data through ("FILETMP1" and "FILETMP2") unless
// they exist. Returns 0.
extern "C" int FUN_101b2260(void)
{
    if (DAT_11b1bb48 == 0)
        DAT_11b1bb48 = DAT_11b0b938(FILE_BUFFER_SIZE, "FILETMP1");
    if (DAT_11b1bb4c == 0)
        DAT_11b1bb4c = DAT_11b0b938(FILE_BUFFER_SIZE, "FILETMP2");
    return 0;
}

// 0x101b22b0 (called by the render shutdown). Frees the two file buffers. Returns 0.
extern "C" int FUN_101b22b0(void)
{
    if (DAT_11b1bb48 != 0)
        DAT_11b1ba40(DAT_11b1bb48);
    if (DAT_11b1bb4c != 0)
        DAT_11b1ba40(DAT_11b1bb4c);
    DAT_11b1bb48 = 0;
    DAT_11b1bb4c = 0;
    return 0;
}

// 0x101b2580 (movie start, called by the Map_PlayMovie script command). Drops the previous frame buffer. Returns 0.
extern "C" int FUN_101b2580(void)
{
    if (DAT_11b1bb54 != 0)
        free(DAT_11b1bb54);
    DAT_11b1bb54 = 0;
    return 0;
}

// 0x101b25a0 (movie decode). Asks MMV3 to decode the next frame into the frame buffer; `command` is a file name
// to open (see FUN_101b27d0), MMV3's 0 = decode the next frame of the open file or 2 = skip to the next block.
// Keeps the frame's size. Returns 1 when a frame came out, else 0.
extern "C" int FUN_101b25a0(int command)
{
    if (DAT_11b1bb54 == 0)
        return 0;
    int width = DAT_11b1bb58;
    int height = DAT_11b1bb64;
    if (DAT_11b1bb84(command, DAT_11b1bb54, MOVIE_BUFFER_SIZE_ARGUMENT, &width, &height, 1) == 0)
        return 0;
    DAT_11b1bb58 = width;
    DAT_11b1bb64 = height;
    return 1;
}

// 0x101b2610 (movie close). Frees the frame buffer, closes the movie file in MMV3 and the handle kept here. Returns 0.
extern "C" int FUN_101b2610(void)
{
    if (DAT_11b1bb54 != 0)
        free(DAT_11b1bb54);
    DAT_11b1bb54 = 0;
    DAT_11b1bb84(MOVIE_COMMAND_CLOSE, 0, MOVIE_BUFFER_SIZE_ARGUMENT, 0, 0, 1);
    if (DAT_11b1bb50 != 0)
        fclose(DAT_11b1bb50);
    DAT_11b1bb50 = 0;
    return 0;
}

// 0x101b27d0 (opens a movie). Replaces the frame buffer with a fresh one, forgets the old movie file and has MMV3
// open `path` and decode its first frame. Returns 1 when that worked, else 0.
extern "C" int FUN_101b27d0(const char *path)
{
    DAT_11b1bb58 = 0;
    DAT_11b1bb64 = 0;
    if (DAT_11b1bb54 != 0)
        free(DAT_11b1bb54);
    DAT_11b1bb54 = 0;
    DAT_11b1bb54 = malloc(MOVIE_FRAME_BUFFER_SIZE);
    if (DAT_11b1bb50 != 0)
        fclose(DAT_11b1bb50);
    DAT_11b1bb50 = 0;
    DAT_11b1bb60 = 0;
    if (FUN_101b25a0((int)path) == 0)
        return 0;
    DAT_11b1bb60 = 0;
    return 1;
}

// What Packs_Load says when an export of packs.dll is missing: "<name> was not found." (Shift-JIS).
#define PACKS_NOT_FOUND "\x82\xaa\x8c\xa9\x82\xc2\x82\xa9\x82\xe8\x82\xdc\x82\xb9\x82\xf1\x81\x42"

// Looks up the export `name` of packs.dll in `slot`; shows an error box when it is missing.
#define LOAD_PACKS_EXPORT(type, slot, name, notFoundName)                                                   \
    slot = (type)GetProcAddress(packs, name);                                                               \
    if (slot == 0)                                                                                          \
        MessageBoxA(0, notFoundName PACKS_NOT_FOUND, "ERROR!!", 0)

// 0x101b2670 (Packs_Load, called at start-up). Loads bin\packs.dll (or packs.dll from the search path) and looks
// up its exports into DAT_11b1bb68..DAT_11b1bb84. Returns 1, or 0 after an error box when the DLL is missing.
extern "C" int FUN_101b2670(void)
{
    DAT_11b1bb54 = 0;
    HMODULE packs = LoadLibraryA("./bin/packs.dll");
    DAT_11b1bb88 = packs;
    if (packs == 0)
    {
        packs = LoadLibraryA("packs.dll");
        if (packs == 0)
        {
            MessageBoxA(0, "packs.dll" PACKS_NOT_FOUND, "ERROR!!", 0);
            return 0;
        }
    }
    LOAD_PACKS_EXPORT(ExecPackFunction, DAT_11b1bb68, "ExecPack", "ExecPack");
    LOAD_PACKS_EXPORT(ExecUnpackFunction, DAT_11b1bb6c, "ExecUnpack", "ExecUnpack");
    LOAD_PACKS_EXPORT(BmpUnpackFunction, DAT_11b1bb70, "BMPUnpack", "BMPUnpack");
    LOAD_PACKS_EXPORT(BmpPackFunction, DAT_11b1bb74, "BMPPack", "BMPPack");
    LOAD_PACKS_EXPORT(BmpSaveFunction, DAT_11b1bb78, "BMPSave", "BMPSave");
    LOAD_PACKS_EXPORT(BmpLoadFunction, DAT_11b1bb7c, "BMPLoad", "BMPLoad");
    LOAD_PACKS_EXPORT(SaveJpegFunction, DAT_11b1bb80, "SaveJpeg", "JpegSave");
    LOAD_PACKS_EXPORT(Mmv3Function, DAT_11b1bb84, "MMV3", "MMV3");
    return 1;
}

// 0x101b2850. Clears a slot: every field 0, no id (-1), no buffers.
UnusedSlot::UnusedSlot()
{
    m_0000 = 0;
    m_0004 = 0;
    m_0008 = 0;
    m_000c = 0;
    m_13ac = 0;
    m_0018 = 0;
    m_001c = 0;
    m_0020 = 0;
    m_003c = 0;
    m_0038 = 0;
    m_0034 = 0;
    m_0040 = 0;
    m_0044 = 0;
    m_0074 = 0;
    m_139c = 0;
    m_0068 = 0;
    id = -1;
    memset(buffers, 0, sizeof(buffers));
}

// 0x101b28b0. Frees the buffers the slot owns.
UnusedSlot::~UnusedSlot()
{
    for (int i = 0; i < UNUSED_SLOT_BUFFER_COUNT; i++)
    {
        if (buffers[i] != 0)
            free(buffers[i]);
        buffers[i] = 0;
    }
}
