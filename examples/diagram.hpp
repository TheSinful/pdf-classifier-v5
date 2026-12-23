#pragma once

#include <mupdf/fitz.h>
#include <pdf_classifier_lib/object.hpp>
#include <pdf_classifier_lib/result.hpp>
#include <regex>
#include <shared/result.h>

// "Fig N: caption", tolerant of the OCR noise in the test document: any case,
// "Fig 1 : x", odd separators (an unknown-glyph character, "Fig 1' x", "Fig 2_: x"), junk before
// the number ("Fig .1: x") and a missing number ("Fig?: x"). Gaps may cross
// lines, since the text is split wherever the font changes. A bare "Fig N" with
// no separator and caption is how datatables label their key column, so it
// doesn't match.
//
// The word itself can be misread as "F1g", "f\9" or "F." ("F." only counts when a
// number follows, so "F.ront" doesn't match). After a number, the caption may sit up
// to two lines further on, past lines with no letters ("Fig 7·\n0\ny, rear"). Without
// a number it must follow the separator directly, or "Fig.8\nDMC" (a datatable
// label) would match. Group 1 is the number, group 2 the caption.
inline const std::regex FIG_NUM_PATTERN(
    R"(\b(?:fig|f[1il|\\][g9]|f(?=\s*\.\s*\d))\s*[^A-Za-z0-9\s]*\s*(?:(\d+)\s*[^A-Za-z0-9\s]+\s*(?:[^A-Za-z\n]*\n){0,2}|[^A-Za-z0-9\s]+)\s*([^\n]*[A-Za-z][^\n]*))",
    std::regex_constants::icase);

// The illustration reference printed on every diagram of the test document
// ("C267/43", "C267/168-1"). It survives OCR on most diagrams whose caption is
// unreadable, and appears on no other kind of page. The slash is sometimes read
// as "1" ("C2671344").
inline const std::regex DRAWING_REF_PATTERN(R"(\bC\s*2\s*6\s*7\s*[/1Il|]\s*\d\S*)", std::regex_constants::icase);

class Diagram : public ObjectWith<TextExtraction> {
public:
  explicit Diagram(int page, Attached& att) : ObjectWith(page, att) {}

  ClassificationResult classify(Attached& att) override;
  ExtractionResult extract(Attached& att) override;

  ClassificationResult evaluate_capability_failures(const std::vector<CapabilityFailure>& failures) override {
    return ClassificationResult::fail(failures.front().reason);
  }

  int fig_num = 0;
  std::string caption{""};     // empty when no caption could be read
  std::string drawing_ref{""}; // as read, e.g. "C267/43"; empty when not found

private:
  bool find_figure_text();
  bool find_drawing_ref();
  ClassificationResult contains_image(Attached& att);
};

DEFINE_OBJECT(diagram, Diagram);
