#include "diagram.hpp"

ClassificationResult Diagram::contains_valid_figure_text() {
  std::smatch matches;

  if (std::regex_search(compressed_text, matches, FIG_NUM_PATTERN)) {
    // The number can be missing from the OCR text ("Fig?: Hubs"); fig_num stays 0 then.
    if (matches[1].length() > 0)
      fig_num = std::stoi(matches[1].str());
    caption = matches[2].str();
    return ClassificationResult::ok();
  } else {
    return ClassificationResult::fail("failed to find figure text");
  }
}

ClassificationResult Diagram::contains_image(Attached& att) {
  if (att.has_image()) {
    return ClassificationResult::ok();
  } else {
    return ClassificationResult::fail("doesn't contain an image.");
  }
}

ClassificationResult Diagram::classify(Attached& att) {
  // No "Chapter" text check: OCR drops the word on some real diagrams, and the
  // figure text already rejects every chapter, subchapter and blank page.
  UNWRAP(contains_image(att));
  UNWRAP(contains_valid_figure_text());

  return ClassificationResult::ok();
}

ExtractionResult Diagram::extract(Attached&) {
  return ExtractionResult::ok(nlohmann::json{{"fig_num", fig_num}, {"caption", caption}});
}


