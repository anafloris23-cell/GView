#include "Images.hpp"

namespace GView::GenericPlugins::Droppper::Images
{
// https://en.wikipedia.org/wiki/PNG#File_format
// constexpr uint64 IMAGE_PNG_MAGIC = 0x0A1A0A0D474E5089;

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

bool BMP::Check(uint64 offset, DataCache& file, BufferView precachedBuffer, Finding& finding)
{
    return true;
}

} // namespace GView::GenericPlugins::Droppper::Images
