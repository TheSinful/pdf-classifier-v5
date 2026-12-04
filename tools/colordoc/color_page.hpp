#pragma once

#include "palette.hpp"
#include <cstdint>
#include <mupdf/fitz.h>
#include <pdf_classifier_lib/object.hpp>
#include <string>

/// Side of the square pixmap a page is rendered down to before sampling.
/// Nothing on a colordoc page varies spatially, so this only needs to be large
/// enough that a page which *isn't* a flat fill is detectable.
inline constexpr int SAMPLE_DIM = 16;

/// Pixels ignored on every edge of that pixmap. The fill bleeds past the trim,
/// but the rasteriser can still blend the outermost row against the page
/// boundary; the margin keeps that out of the sample.
inline constexpr int SAMPLE_MARGIN = 2;

bool within_tolerance(Rgb a, Rgb b);
std::string rgb_to_string(Rgb c);

/// A colordoc page is one flat monochromatic fill, so its entire classification
/// surface is a single RGB triple.
///
/// `sample()` renders the page and reads that triple back, refusing to average:
/// a page that is *not* uniform is a document-generator bug, and is reported as
/// a failure rather than silently resolved to a nearby class. That refusal is
/// what keeps "this page is class X" objectively decidable, which is the whole
/// point of the tool.
///
/// Holds only plain data, so it is safe to keep from classify through extract.
class ColorPage
{
  public:
    ColorPage() = default;

    ColorPage(const ColorPage &) = delete;
    ColorPage &operator=(const ColorPage &) = delete;

    /// Renders `att`'s page and reads its color into `color`. Idempotent: once a
    /// sample has succeeded, later calls return ok without re-rendering.
    ClassificationResult sample(Attached &att);

    /// `sample()`, then fail unless the color is `expected`. `class_name` only
    /// ever appears in the failure reason.
    ClassificationResult expect(Attached &att, Rgb expected, const char *class_name);

    bool is_sampled() const noexcept
    {
        return sampled;
    }

    Rgb color{};

  private:
    bool sampled = false;
};
