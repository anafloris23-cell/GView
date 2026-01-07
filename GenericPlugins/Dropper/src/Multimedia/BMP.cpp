#include "Images.hpp"

namespace GView::GenericPlugins::Droppper::Images
{
// https://en.wikipedia.org/wiki/BMP_file_format
constexpr uint16 IMAGE_BMP_MAGIC_BM = 0x4D42; // 'B' = 0x42, 'M' = 0x4D little-endian

const std::string_view BMP::GetName() const
{
    return "BMP";
}

Category BMP::GetCategory() const
{
    return Category::Image;
}

Subcategory BMP::GetSubcategory() const
{
    return Subcategory::BMP;
}

const std::string_view BMP::GetOutputExtension() const
{
    return "bmp";
}

Priority BMP::GetPriority() const
{
    return Priority::Binary;
}

bool BMP::ShouldGroupInOneFile() const
{
    return false;
}

static inline uint16_t LE16(const uint8_t* p) { uint16_t v; memcpy(&v,p,2); return v; }
static inline uint32_t LE32(const uint8_t* p) { uint32_t v; memcpy(&v,p,4); return v; }
static inline int32_t  LE32S(const uint8_t* p) { int32_t v; memcpy(&v,p,4); return v; }

bool BMP::Check(uint64 offset, DataCache& file, BufferView precachedBuffer, Finding& finding)
{
    CHECK(precachedBuffer.IsValid(), false, "");
    CHECK(precachedBuffer.GetLength() >= 2, false, ""); // Need at least magic bytes

    // Verificare magic "BM" (2 bytes)
    CHECK(IsMagicU16(precachedBuffer, IMAGE_BMP_MAGIC_BM), false, "");

    // Read enough data for full header validation (14 BITMAPFILEHEADER + up to 124 bytes DIB header)
    auto buffer = file.CopyToBuffer(offset, 138, true);
    CHECK(buffer.IsValid(), false, "");
    CHECK(buffer.GetLength() >= 26, false, ""); // 14 BITMAPFILEHEADER + minimum DIB(12)

    const auto* d = reinterpret_cast<const uint8_t*>(buffer.GetData());

    // BITMAPFILEHEADER
    const uint32_t bfSize    = LE32(d + 2);
    const uint32_t bfOffBits = LE32(d + 10);

    // DIB header size
    const uint32_t biSize = LE32(d + 14);
    // Verificare tipul de DIB header
    CHECK(biSize == 12 || biSize == 40 || biSize == 52 || biSize == 56 || biSize == 108 || biSize == 124, false, "");

    // Verificare este în buffer DIB header complet
    CHECK(buffer.GetLength() >= 14u + biSize, false, "");

    int32_t width = 0, height = 0;
    uint16_t planes = 0, bpp = 0;
    uint32_t compression = 0, biSizeImage = 0, colorsUsed = 0;

    if (biSize == 12) {
        // BITMAPCOREHEADER: width/height pe 16-bit
        width  = (int32_t) LE16(d + 18);
        height = (int32_t) LE16(d + 20);
        planes = LE16(d + 22);
        bpp    = LE16(d + 24);
        compression = 0;
    } else {
        // BITMAPINFOHEADER+ (40+)
        width       = LE32S(d + 18);
        height      = LE32S(d + 22);
        planes      = LE16(d + 26);
        bpp         = LE16(d + 28);
        compression = LE32(d + 30);
        biSizeImage = LE32(d + 34);
        colorsUsed  = LE32(d + 46);
    }

    CHECK(width > 0, false, "");
    CHECK(height != 0, false, "");
    CHECK(planes == 1, false, "");
    CHECK(bpp == 1 || bpp == 4 || bpp == 8 || bpp == 16 || bpp == 24 || bpp == 32, false, "");

    // compresie compatibilă (minim util)
    if (biSize != 12) {
        if (compression == 1) CHECK(bpp == 8, false, "");        // BI_RLE8
        if (compression == 2) CHECK(bpp == 4, false, "");        // BI_RLE4
        if (compression == 3 || compression == 6) CHECK(bpp == 16 || bpp == 32, false, ""); // BITFIELDS/ALPHABITFIELDS
        CHECK(compression == 0 || compression == 1 || compression == 2 || compression == 3 || compression == 6, false, "");
    }

    // calcul cât "ar trebui" să fie zona de headere înainte de pixeli (paletă + masks)
    uint64_t extraMasks = 0;
    if (biSize == 40 && (compression == 3 || compression == 6)) {
        extraMasks = (compression == 6) ? 16 : 12;
    }

    uint64_t paletteBytes = 0;
    if (bpp <= 8) {
        uint32_t n = colorsUsed;
        if (n == 0) n = 1u << bpp;
        paletteBytes = (biSize == 12) ? (uint64_t)n * 3ull : (uint64_t)n * 4ull;
    }

    const uint64_t minOffBits = 14ull + (uint64_t)biSize + extraMasks + paletteBytes;
    CHECK(bfOffBits >= minOffBits, false, "");

    // pixel array size (necompresat / generic)
    const uint32_t absH = (uint32_t) (height < 0 ? -height : height);
    const uint64_t rowBits  = (uint64_t)(uint32_t)width * (uint64_t)bpp;
    const uint64_t rowBytes = ((rowBits + 31ull) / 32ull) * 4ull;
    uint64_t pixelBytes = rowBytes * (uint64_t)absH;

    // dacă biSizeImage e setat și pare ok, îl poți prefera pentru unele cazuri
    if (biSizeImage != 0 && biSizeImage < pixelBytes * 8)
        pixelBytes = biSizeImage;

    finding.start  = offset;
    finding.end    = offset + (uint64)bfOffBits + pixelBytes;
    finding.result = Result::Buffer;

    return true;
}

} // namespace GView::GenericPlugins::Droppper::Images
