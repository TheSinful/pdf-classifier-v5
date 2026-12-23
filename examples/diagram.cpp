#include "diagram.hpp"

bool Diagram::find_figure_text() {
  std::smatch matches;
  if (!std::regex_search(compressed_text, matches, FIG_NUM_PATTERN))
    return false;

  // The number can be missing from the OCR text ("Fig?: Hubs"); fig_num stays 0 then.
  if (matches[1].length() > 0)
    fig_num = std::stoi(matches[1].str());
  caption = matches[2].str();
  return true;
}

bool Diagram::find_drawing_ref() {
  std::smatch matches;
  if (!std::regex_search(compressed_text, matches, DRAWING_REF_PATTERN))
    return false;

  drawing_ref = matches[0].str();
  return true;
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

  // Either the caption or the drawing reference is enough: OCR garbles the caption
  // on some diagrams and the reference on others. Both run, so extract() gets
  // whatever could be read.
  const bool has_caption = find_figure_text();
  const bool has_reference = find_drawing_ref();
  if (!has_caption && !has_reference)
    return ClassificationResult::fail("failed to find figure text or drawing reference");

  return ClassificationResult::ok();
}

ExtractionResult Diagram::extract(Attached&) {
  return ExtractionResult::ok(nlohmann::json{
      {"fig_num", fig_num},
      {"caption", caption},
      {"drawing_ref", drawing_ref.empty() ? nlohmann::json(nullptr) : nlohmann::json(drawing_ref)},
  });
}
