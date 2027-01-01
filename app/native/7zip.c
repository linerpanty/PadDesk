// pntsetup 7z-tools runs in a fresh Android cache directory, outside the guest.
// SevenZip checks the download and both outputs against the pinned release.
// Read only the console pair. Never run the installer or use archive paths as output paths.
#include <fcntl.h>
#include <string.h>
#include <unistd.h>
#include "7z.h"
#include "7zAlloc.h"
#include "7zCrc.h"
#include "7zFile.h"

static const ISzAlloc alloc = {SzAlloc, SzFree};

// The SFX stub contains the signature too. Require a complete start header and its CRC.
static int find_archive(CSzFile *file) {
    static Byte stub[256 * 1024];
    size_t n = sizeof stub;
    if (File_Read(file, stub, &n)) return 0;
    for (size_t i = 0; i + k7zStartHeaderSize <= n; ++i) {
        const Byte *h = stub + i;
        if (memcmp(h, k7zSignature, k7zSignatureSize)) continue;
        UInt32 crc = (UInt32)h[8] | (UInt32)h[9] << 8 | (UInt32)h[10] << 16 | (UInt32)h[11] << 24;
        if (CrcCalc(h + 12, 20) != crc) continue;
        Int64 at = (Int64)i;
        return File_Seek(file, &at, SZ_SEEK_SET) == 0;
    }
    return 0;
}

static int save_tool(const char *name, const Byte *data, size_t n) {
    int fd = open(name, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW, 0600);
    if (fd < 0) return 0;
    ssize_t wrote = write(fd, data, n);
    return close(fd) == 0 && wrote == (ssize_t)n;
}

int extract_7z_tools(void) {
    CFileInStream file = {0};
    if (InFile_Open(&file.file, "7zip.exe")) return 1;
    FileInStream_CreateVTable(&file);
    CrcGenerateTable();
    CLookToRead2 stream = {0};
    Byte buffer[32768];
    LookToRead2_CreateVTable(&stream, False);
    stream.realStream = &file.vt;
    stream.buf = buffer;
    stream.bufSize = sizeof buffer;
    LookToRead2_INIT(&stream)
    CSzArEx db;
    SzArEx_Init(&db);
    UInt32 block = (UInt32)-1;
    Byte *data = NULL;
    size_t size = 0;
    unsigned found = 0;
    if (find_archive(&file.file) && SzArEx_Open(&db, &stream.vt, &alloc, &alloc) == SZ_OK) {
        const char *names[] = {"7z.exe", "7z.dll"};
        for (UInt32 i = 0; i < db.NumFiles && found != 3; ++i) {
            UInt16 name[7];
            if (SzArEx_IsDir(&db, i) || SzArEx_GetFileNameUtf16(&db, i, NULL) != 7) continue;
            SzArEx_GetFileNameUtf16(&db, i, name);
            for (unsigned j = 0; j < 2; ++j) {
                unsigned k = 0;
                while (k < 7 && name[k] == (Byte)names[j][k]) ++k;
                if (k != 7) continue;
                size_t offset, len;
                if (SzArEx_Extract(&db, &stream.vt, i, &block, &data, &size, &offset, &len, &alloc, &alloc) != SZ_OK ||
                    !len || len > 4 * 1024 * 1024 || !save_tool(names[j], data + offset, len)) goto end;
                found |= 1u << j;
            }
        }
    }
end:
    ISzAlloc_Free(&alloc, data);
    SzArEx_Free(&db, &alloc);
    File_Close(&file.file);
    return found == 3 ? 0 : 1;
}
