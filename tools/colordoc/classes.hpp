#pragma once

#include "color_page.hpp"
#include <cstdint>
#include <pdf_classifier_lib/object.hpp>

/// The colordoc schema, mirroring the shape of the reference project in
/// `examples/`:
///
///     section                 root, organizational
///     +- subsection           organizational
///        +- figure            dependent, first in pair
///        +- caption           dependent, second in pair
///
/// Every classify function is the same test - "is this page my color?" - so any
/// disagreement with the ground truth emitted by `generate_doc.py` is an engine
/// bug rather than a classification ambiguity.

class ColorObject : public Object
{
  public:
    ColorObject(uint32_t page, Attached &att, Rgb expected, const char *name)
        : Object(static_cast<int>(page), att), expected_(expected), name_(name)
    {
    }

    ClassificationResult classify(Attached &att) override;
    ExtractionResult extract(Attached &att) override;

  protected:
    Rgb expected_;
    const char *name_;

    /// Sampled in classify, read back in extract, so a page renders only once.
    ColorPage sample_;
};

class Section : public ColorObject
{
  public:
    Section(uint32_t page, Attached &att) : ColorObject(page, att, SECTION_COLOR, "section") {}
};
DEFINE_OBJECT(section, Section);

class SubSection : public ColorObject
{
  public:
    SubSection(uint32_t page, Attached &att) : ColorObject(page, att, SUBSECTION_COLOR, "subsection") {}
};
DEFINE_OBJECT(subsection, SubSection);

class Figure : public ColorObject
{
  public:
    Figure(uint32_t page, Attached &att) : ColorObject(page, att, FIGURE_COLOR, "figure") {}
};
DEFINE_OBJECT(figure, Figure);

class Caption : public ColorObject
{
  public:
    Caption(uint32_t page, Attached &att) : ColorObject(page, att, CAPTION_COLOR, "caption") {}
};
DEFINE_OBJECT(caption, Caption);
