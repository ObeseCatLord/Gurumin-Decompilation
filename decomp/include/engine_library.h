// The engine library at 0x101b2000-0x101b28df (the start of the engine's own code, before the C runtime): the tracked
// allocator behind DAT_11b0b938/DAT_11b1ba40, the two 2 MB file buffers, the movie player and the loader of Packs.dll.
// engine_library.cpp holds them, game_file.cpp the GameFile methods that sit between them.
#ifndef GURUMIN_ENGINE_LIBRARY_H
#define GURUMIN_ENGINE_LIBRARY_H

#include <stdio.h>

#include "engine_memory.h"

// ---- Tracked allocator -------------------------------------------------------------------------------------------
enum
{
    ALLOCATION_SLOT_COUNT = 0x1000,      // blocks the tracker can hold at once
    ALLOCATION_TAG_SIZE = 16,            // bytes of a block's tag (15 characters and the terminator)
    ALLOCATION_TAG_LENGTH = 15,          // characters of the tag that are kept
    ALLOCATION_SIZE_LIMIT = 100000000    // larger requests (and zero-byte ones) are refused
};

extern "C" void *DAT_11b07938[ALLOCATION_SLOT_COUNT];                       // the live blocks, 0 = free slot
extern "C" char DAT_11b0ba40[ALLOCATION_SLOT_COUNT][ALLOCATION_TAG_SIZE];   // the tag of each block
extern "C" char DAT_11b1ba48[8];                                            // "Unknown": the tag of untracked memory

// Engine callback slots the start-up code clears (their users are not recovered yet).
extern "C" int DAT_11b07538;
extern "C" int DAT_11b0753c;
extern "C" int DAT_11b07540;
extern "C" int DAT_11b07544;
extern "C" int DAT_11b07548;
extern "C" char DAT_11b0b940;
// 0x101b55d0: the C runtime's memcpy, what DAT_11b07530 points at.
extern "C" void *FUN_101b55d0(void *dst, const void *src, int size);

// ---- File buffers -----------------------------------------------------------------------------------------------
enum
{
    FILE_BUFFER_SIZE = 0x200000          // each of the two buffers GameFile reads packed data through
};

extern "C" void *DAT_11b1bb48;           // buffer 1 ("FILETMP1"): the packed data as read from the file
extern "C" void *DAT_11b1bb4c;           // buffer 2 ("FILETMP2"): the unpacked data

// ---- Packs.dll ---------------------------------------------------------------------------------------------------
// The exports of bin\packs.dll, looked up by Packs_Load. The signatures are those of decomp_packs.
typedef int (__cdecl *ExecPackFunction)(void *, void *, int);
typedef int (__cdecl *ExecUnpackFunction)(const void *packed, void *unpacked, int packedSize);
typedef int (__cdecl *BmpUnpackFunction)(const void *packed, int packedSize, void *rgb, int *width, int *height);
typedef int (__cdecl *BmpPackFunction)(void *, void *, int, int, int);
typedef int (__cdecl *BmpSaveFunction)(void *, void *, int, int, int);
// BMPLoad: the image file decoder (JPEG or similar): reads the file `path` into the RGB buffer `rgb` and, when `alpha`
// is not 0, the alpha buffer; `flag` 1 = the decoder only reads what it needs for a generated alpha.
typedef int (__cdecl *BmpLoadFunction)(const char *path, void *rgb, void *alpha, int flag);
// SaveJpeg: saves a BGR picture as a JPEG.
typedef void (__cdecl *SaveJpegFunction)(const char *path, unsigned char *pixels, int width, int height, int quality, int flags);
// MMV3 reads Gurumin's movie container: command = a file name to open, 0 = continue, 1 = close, 2 = next block;
// decodes one frame into pixels and its size into *width / *height.
typedef int (__cdecl *Mmv3Function)(int command, void *pixels, int bufferSize, int *width, int *height, int unused);

extern "C" void *DAT_11b1bb88;                 // the module handle of packs.dll
extern "C" ExecPackFunction DAT_11b1bb68;      // "ExecPack"
extern "C" ExecUnpackFunction DAT_11b1bb6c;    // "ExecUnpack"
extern "C" BmpUnpackFunction DAT_11b1bb70;     // "BMPUnpack"
extern "C" BmpPackFunction DAT_11b1bb74;       // "BMPPack"
extern "C" BmpSaveFunction DAT_11b1bb78;       // "BMPSave"
extern "C" BmpLoadFunction DAT_11b1bb7c;       // "BMPLoad"
extern "C" SaveJpegFunction DAT_11b1bb80;      // "SaveJpeg"
extern "C" Mmv3Function DAT_11b1bb84;          // "MMV3"

// ---- Movie player ------------------------------------------------------------------------------------------------
enum
{
    MOVIE_COMMAND_CLOSE = 1,             // MMV3: close the movie file
    MOVIE_COMMAND_NEXT = 2,              // MMV3: move to the next block
    MOVIE_FRAME_BUFFER_SIZE = 0xe1000,   // bytes of the decoded frame (one 32-bit word per pixel pair)
    MOVIE_BUFFER_SIZE_ARGUMENT = 0x780   // the buffer size argument MMV3 is always given
};

extern "C" FILE *DAT_11b1bb50;           // the open movie file (closed by the player)
extern "C" void *DAT_11b1bb54;           // the decoded frame (0xe1000 bytes)
extern "C" int DAT_11b1bb58;             // width of the decoded frame
extern "C" int DAT_11b1bb60;             // set to 0 whenever a movie is opened
extern "C" int DAT_11b1bb64;             // height of the decoded frame

// ---- Unused slot array -------------------------------------------------------------------------------------------
// The engine library's 0x13d0-byte record. The array of 0x20 at 0x108393e8 is built and torn down at start-up and exit
// (the vector constructor/destructor stubs 0x101d4f90 / 0x101d5b00) but nothing in the game reads or writes a slot,
// so only the fields the constructor sets are known.
enum
{
    UNUSED_SLOT_COUNT = 0x20,            // slots in the array
    UNUSED_SLOT_BUFFER_COUNT = 0x40      // buffer pointers a slot owns (freed by its destructor)
};

struct UnusedSlot
{
    int m_0000;                          // 0x00: set to 0
    int m_0004;                          // 0x04: set to 0
    int m_0008;                          // 0x08: set to 0
    int m_000c;                          // 0x0c: set to 0
    int id;                              // 0x10: -1 = no id
    char pad_0014[4];
    int m_0018;                          // 0x18: set to 0
    int m_001c;                          // 0x1c: set to 0
    int m_0020;                          // 0x20: set to 0
    char pad_0024[0x10];
    int m_0034;                          // 0x34: set to 0
    int m_0038;                          // 0x38: set to 0
    int m_003c;                          // 0x3c: set to 0
    int m_0040;                          // 0x40: set to 0
    int m_0044;                          // 0x44: set to 0
    char pad_0048[0x20];
    char m_0068;                         // 0x68: set to 0
    char pad_0069[0xb];
    char m_0074;                         // 0x74: set to 0
    char pad_0075[0x1274 - 0x75];
    void *buffers[UNUSED_SLOT_BUFFER_COUNT];   // 0x1274: owned blocks, freed and cleared by the destructor
    char pad_1374[0x28];
    char m_139c;                         // 0x139c: set to 0
    char pad_139d[0xf];
    int m_13ac;                          // 0x13ac: set to 0
    char pad_13b0[0x20];
    UnusedSlot();                        // 0x101b2850
    ~UnusedSlot();                       // 0x101b28b0
};

// Engine library entry points: the names are the ones symbols.tsv gives them.
extern "C" int FUN_101b21c0(void);                               // 0x101b21c0 (engine start-up): clears the tracker, installs the engine's allocator
extern "C" void *FUN_101b20e0(int size, const char *tag);        // 0x101b20e0 Mem_Alloc: tracked malloc
extern "C" void FUN_101b2040(void *block);                       // 0x101b2040 Mem_Free: tracked free
extern "C" int FUN_101b2260(void);                               // 0x101b2260: allocates the two file buffers
extern "C" int FUN_101b22b0(void);                               // 0x101b22b0: frees them
extern "C" int FUN_101b2580(void);                               // 0x101b2580: starts the movie library
extern "C" int FUN_101b25a0(int command);                        // 0x101b25a0: decodes the next frame
extern "C" int FUN_101b2610(void);                               // 0x101b2610: closes the movie
extern "C" int FUN_101b2670(void);                               // 0x101b2670 Packs_Load: loads bin\packs.dll
extern "C" int FUN_101b27d0(const char *path);                   // 0x101b27d0: opens a movie file in the player

#endif
