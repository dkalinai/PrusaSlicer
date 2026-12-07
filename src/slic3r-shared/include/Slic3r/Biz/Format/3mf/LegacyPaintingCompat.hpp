///|/ PrusaSlicer is released under the terms of the AGPLv3 or higher
///|/
#ifndef slic3r_Format_3mf_LegacyPaintingCompat_hpp_
#define slic3r_Format_3mf_LegacyPaintingCompat_hpp_

#include <string_view>

namespace Slic3r::format_3MF::Legacy {

// XML attribute PrusaSlicer 2.x writes/reads on <triangle> elements, holding the
// per-triangle multi-material segmentation state as a compact string. The core-spec
// (3.x) writer additionally emits this attribute (dual-write) so that 2.x readers,
// which never look at Metadata/Slic3r_facets_annotation.json, still see MM painting.
constexpr const char* MM_SEGMENTATION_ATTR = "slic3rpe:mmu_segmentation";

// <metadata name="..."> key telling a 2.x reader which encoding version the inline
// MM_SEGMENTATION_ATTR values use (see TriangleSplittingData::minimum_required_painting_version()).
// The core-spec writer only ever dual-writes when the whole model needs version 1,
// so this is always written with value "1".
constexpr const char* MM_PAINTING_VERSION_METADATA_NAME = "slic3rpe:MmPaintingVersion";

// Check the complete tree before handing foreign data to the unchecked facet decoder.
inline bool is_valid_triangle_painting(std::string_view data)
{
    if (data.empty())
        return true;
    if (data.find_first_not_of("0123456789ABCDEF") != std::string_view::npos)
        return false;
    size_t pos = data.size();
    auto next = [&]() {
        const char c = data[--pos];
        return c <= '9' ? c - '0' : c - 'A' + 10;
    };
    size_t pending = 1;
    while (pending > 0) {
        if (pos == 0)
            return false;
        const int code = next();
        --pending;
        if ((code & 3) != 0) {
            pending += (code & 3) + 1;
        } else if ((code & 12) == 12) {
            if (pos == 0)
                return false;
            if (next() == 14) {
                if (pos < 2)
                    return false;
                const int lo = next();
                const int hi = next();
                if ((lo | (hi << 4)) + 17 > 255)
                    return false;
            }
        }
    }
    return pos == 0;
}

} // namespace Slic3r::format_3MF::Legacy

#endif // slic3r_Format_3mf_LegacyPaintingCompat_hpp_
