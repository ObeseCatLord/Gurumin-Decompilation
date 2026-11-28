// Engine file wrapper (most methods live in the engine library at 0x101b2xxx).

#include <stdio.h>
#include <string.h>

#include "engine_library.h"
#include "game_file.h"

// 0x101ad9e0. Constructor: no file open yet. (The same code is shared with KeyTrack's constructor.)
GameFile::GameFile()
{
    handle = 0;
}

// Largest piece GameFile::Read hands to fread at once.
#define READ_CHUNK_SIZE 0x8000

// 0x101b22f0. Closes the open file, if any.
void GameFile::Close()
{
    if (handle != 0)
        fclose(handle);
    handle = 0;
}

// 0x101b2570. Closes the file.
GameFile::~GameFile()
{
    Close();
}

// 0x101b2310. Closes any open file, opens `path` with the stdio `mode` and remembers its base name. Returns 1 when
// the file opened and 0 when `path` is empty or the file cannot be opened.
int GameFile::Open(const char *path, const char *mode)
{
    if (path == 0)
        return 0;
    if (*path == 0)
        return 0;
    Close();
    FUN_10161120(name, path);
    handle = fopen(path, mode);
    return handle != 0;
}

// 0x101b2360. Non-zero once a read has hit the end of the file.
int GameFile::AtEnd()
{
    return feof(handle);
}

// 0x101b2370. The current file position (callers seek to the end first to get the size).
int GameFile::Size()
{
    return ftell(handle);
}

// 0x101b2380. Moves the file position (origin 0 = start, 1 = current, 2 = end). Returns the fseek result.
int GameFile::Seek(int offset, int origin)
{
    return fseek(handle, offset, origin);
}

// 0x101b23a0. Reads size * count bytes into `buffer`, in pieces of at most 32 KB. Returns the result of the last
// fread, or 0 when no file is open.
int GameFile::Read(void *buffer, int size, int count)
{
    if (handle != 0)
    {
        int remaining = size * count;
        int done = 0;
        while (remaining > READ_CHUNK_SIZE)
        {
            fread((char *)buffer + done, 1, READ_CHUNK_SIZE, handle);
            done += READ_CHUNK_SIZE;
            remaining -= READ_CHUNK_SIZE;
        }
        return fread((char *)buffer + done, 1, remaining, handle);
    }
    return 0;
}

// 0x101b2420. Writes size * count bytes from `buffer`. Returns the fwrite result, or 0 when no file is open.
int GameFile::Write(const void *buffer, int size, int count)
{
    if (handle != 0)
        return fwrite(buffer, size, count, handle);
    return 0;
}

// 0x101b2450. Reads a block stored as a 32-bit packed size followed by the packed bytes (Packs.dll ExecPack format):
// the packed bytes go to the first file buffer, ExecUnpack expands them into the second, and size * count bytes of
// the result are copied to `buffer` (when it is not 0). Returns the result of reading the packed bytes, or 0 when
// no file is open.
int GameFile::ReadPacked(void *buffer, int size, int count)
{
    if (handle != 0)
    {
        int packedSize;
        Read(&packedSize, 1, 4);
        int bytesRead = Read(DAT_11b1bb48, 1, packedSize);
        DAT_11b1bb6c(DAT_11b1bb48, DAT_11b1bb4c, packedSize);
        if (buffer != 0)
            memcpy(buffer, DAT_11b1bb4c, size * count);
        return bytesRead;
    }
    return 0;
}

// 0x101b24e0. Reads a wavelet-packed RGB image (32-bit packed size, then the packed bytes): BMPUnpack expands it
// from the first file buffer into the second, and width * height * 3 bytes of the result are copied to `buffer`.
// Returns the result of reading the packed bytes, or 0 when no file is open.
int GameFile::ReadPackedImage(void *buffer, int width, int height)
{
    if (handle != 0)
    {
        int packedSize;
        int unpackedWidth;
        int unpackedHeight;
        Read(&packedSize, 1, 4);
        int bytesRead = Read(DAT_11b1bb48, 1, packedSize);
        DAT_11b1bb70(DAT_11b1bb48, packedSize, DAT_11b1bb4c, &unpackedWidth, &unpackedHeight);
        memcpy(buffer, DAT_11b1bb4c, width * height * 3);
        return bytesRead;
    }
    return 0;
}
