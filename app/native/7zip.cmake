# Only the public-domain C decoder is linked. No Windows programs are bundled.
# To build offline, set FETCHCONTENT_SOURCE_DIR_LZMASDK to the unpacked release.
include(FetchContent)
if(POLICY CMP0135)
  cmake_policy(SET CMP0135 NEW)
endif()
FetchContent_Declare(lzmasdk
  URL https://github.com/ip7z/7zip/releases/download/26.07/7z2607-src.tar.xz
  URL_HASH SHA256=f1ed25ecc098873afa6de38ebc19c796920f43b28521cd93019a4141da9bebe7
  SOURCE_SUBDIR C)
FetchContent_MakeAvailable(lzmasdk)
set(decoder 7zAlloc 7zArcIn 7zBuf 7zCrc 7zCrcOpt 7zDec 7zFile 7zStream
            Bcj2 Bra Bra86 BraIA64 CpuArch Delta Lzma2Dec LzmaDec)
list(TRANSFORM decoder PREPEND "${lzmasdk_SOURCE_DIR}/C/")
list(TRANSFORM decoder APPEND ".c")
add_library(pnt7z STATIC ${decoder} "${CMAKE_CURRENT_LIST_DIR}/7zip.c")
target_compile_definitions(pnt7z PRIVATE Z7_EXTRACT_ONLY)
target_include_directories(pnt7z PRIVATE "${lzmasdk_SOURCE_DIR}/C")
target_link_libraries(pntsetup PRIVATE pnt7z)
target_compile_definitions(pntsetup PRIVATE PNT_7Z_TOOLS)
