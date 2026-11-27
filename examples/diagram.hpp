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
inline const std::regex FIG_NUM_PATTERN(R"(\bfig\s*[^A-Za-z0-9\s]*\s*(\d*)\s*[^A-Za-z0-9\s]+\s*([^\n]*[A-Za-z][^\n]*))",
                                        std::regex_constants::icase);

class Diagram : public ObjectWith<TextExtraction> {
public:
  explicit Diagram(int page, Attached& att) : ObjectWith(page, att) {}

  ClassificationResult classify(Attached& att) override;
  ExtractionResult extract(Attached& att) override;

  ClassificationResult evaluate_capability_failures(const std::vector<CapabilityFailure> &failures) override {
    return ClassificationResult::fail(failures.front().reason); 
  }

  int fig_num = 0;
  std::string caption{"uninitialized"};

private:
  ClassificationResult contains_valid_figure_text();
  ClassificationResult contains_image(Attached& att);
};

DEFINE_OBJECT(diagram, Diagram);
