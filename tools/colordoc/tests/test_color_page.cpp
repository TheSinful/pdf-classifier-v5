#include "colordoc_fixture.hpp"
#include <format>
#include "color_page.hpp"

using ColorPageTest = ColordocFixture;

// The tolerance comparison is the one piece of arithmetic the whole tool rests
// on, so it is pinned independently of any document.
TEST(ColorPageUnit, WithinToleranceAcceptsExactAndNearMatches) {
  EXPECT_TRUE(within_tolerance(SECTION_COLOR, SECTION_COLOR));

  const Rgb nudged{static_cast<uint8_t>(SECTION_COLOR.r + COLOR_TOLERANCE), SECTION_COLOR.g, SECTION_COLOR.b};
  EXPECT_TRUE(within_tolerance(SECTION_COLOR, nudged)) << "a delta of exactly COLOR_TOLERANCE should still match";
}

TEST(ColorPageUnit, WithinToleranceRejectsDistinctPaletteEntries) {
  EXPECT_FALSE(within_tolerance(SECTION_COLOR, SUBSECTION_COLOR));
  EXPECT_FALSE(within_tolerance(FIGURE_COLOR, CAPTION_COLOR));
  EXPECT_FALSE(within_tolerance(SECTION_COLOR, BLANK_COLOR));

  const Rgb past{static_cast<uint8_t>(SECTION_COLOR.r + COLOR_TOLERANCE + 1), SECTION_COLOR.g, SECTION_COLOR.b};
  EXPECT_FALSE(within_tolerance(SECTION_COLOR, past)) << "a delta of COLOR_TOLERANCE+1 must not match";
}

TEST(ColorPageUnit, RgbToStringFormatsChannelsAsNumbers) {
  // uint8_t formats as a character if it reaches std::format unwidened; this
  // catches that regression, which would silently corrupt every failure reason.
  EXPECT_EQ(rgb_to_string(Rgb{65, 66, 67}), "rgb(65, 66, 67)");
}

// Sampling must recover the exact fill the generator painted, on every page.
TEST_F(ColorPageTest, SamplesEveryPageAsItsGroundTruthColor) {
  for (size_t page = 0; page < pages.size(); ++page) {
    Attached att(ctx, doc, static_cast<uint32_t>(page));
    ColorPage subject;

    EXPECT_TRUE(is_ok(subject.sample(att))) << "page " << page << " (" << pages[page] << ") failed to sample";

    const Rgb expected = expected_color(pages[page]);
    EXPECT_TRUE(within_tolerance(subject.color, expected))
        << "page " << page << " is " << pages[page] << ", expected " << rgb_to_string(expected) << " but sampled "
        << rgb_to_string(subject.color);
  }
}

TEST_F(ColorPageTest, SampleIsIdempotent) {
  Attached att(ctx, doc, 0);
  ColorPage subject;

  ASSERT_TRUE(is_ok(subject.sample(att)));
  const Rgb first = subject.color;

  ASSERT_TRUE(is_ok(subject.sample(att))) << "re-sampling should be a no-op, not a re-render";
  EXPECT_TRUE(within_tolerance(first, subject.color));
}

TEST_F(ColorPageTest, UnsampledUntilASampleSucceeds) {
  ColorPage subject;
  EXPECT_FALSE(subject.is_sampled());

  Attached att(ctx, doc, 0);
  ASSERT_TRUE(is_ok(subject.sample(att)));
  EXPECT_TRUE(subject.is_sampled());
}

// The color survives the Attached it was sampled under: classify samples, then
// the Attached (and the pixmap it owned) dies before extract reads the color.
TEST_F(ColorPageTest, ColorOutlivesTheAttachment) {
  ColorPage subject;
  {
    Attached att(ctx, doc, 0);
    ASSERT_TRUE(is_ok(subject.sample(att)));
  }

  EXPECT_TRUE(within_tolerance(subject.color, expected_color(pages[0])));
}

TEST_F(ColorPageTest, ExpectRejectsEveryOtherClassColor) {
  const Rgb others[] = {SECTION_COLOR, SUBSECTION_COLOR, FIGURE_COLOR, CAPTION_COLOR};
  const Rgb truth = expected_color(pages[0]);

  for (const Rgb other : others) {
    if (within_tolerance(other, truth)) {
      continue;
    }

    Attached att(ctx, doc, 0);
    ColorPage subject;
    EXPECT_TRUE(is_fail(subject.expect(att, other, "other"))) << "page 0 accepted " << rgb_to_string(other);
  }
}

// Out-of-range pages are covered by ClassesTest.OutOfRangePageIsRejectedNotThrown:
// a ColorPage only ever sees a page through an Attached, and an Attached for a
// missing page cannot be constructed.
