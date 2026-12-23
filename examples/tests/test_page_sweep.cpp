#ifndef TEST_PDF_PATH
#error "TEST_PDF_PATH was not defined!"
#endif

// Diagnostic sweep, not a regression test: runs every object's classify (and,
// when it passes, extract) on every page of the test document and writes the
// results as JSON, so failures can be compared against the visualizer's ground
// truth. Disabled by default; run it with
//   classifier_tests --gtest_also_run_disabled_tests --gtest_filter=PageSweep.*
// and set PAGE_SWEEP_OUT to choose the output file (default: page_sweep.json).

#include "chapter.hpp"
#include "classify_helpers.hpp"
#include "diagram.hpp"
#include "subchapter.hpp"
#include "table.hpp"
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <gtest/gtest.h>
#include <mupdf/fitz.h>
#include <nlohmann/json.hpp>

namespace {

constexpr int SWEEP_FIRST_PAGE = 44;
constexpr int SWEEP_LAST_PAGE = 1276;

// Mirrors DEFINE_OBJECT: classify with one Attached, extract with a fresh one.
template <class T> nlohmann::json run_object(fz_context* ctx, fz_document* doc, int page) {
  nlohmann::json out = {{"classify", nullptr}, {"extract", nullptr}};
  std::unique_ptr<T> obj;
  try {
    Attached att(ctx, doc, page);
    obj = std::make_unique<T>(page, att);
    ClassificationResult res = classify_like_engine(*obj, att);
    if (!res.is_ok()) {
      out["classify"] = res.failure();
      return out;
    }
    out["classify"] = "ok";
  } catch (const std::exception& e) {
    out["classify"] = std::string("exception: ") + e.what();
    return out;
  }

  try {
    Attached att(ctx, doc, page);
    ExtractionResult res = obj->extract(att);
    out["extract"] = res.is_ok() ? "ok" : res.failure();
  } catch (const std::exception& e) {
    out["extract"] = std::string("exception: ") + e.what();
  }
  return out;
}

// Diagram's text is protected; this exposes it so the sweep can record the lines
// the figure regex runs over.
struct DiagramTextProbe : Diagram {
  using Diagram::compressed_text;
  using Diagram::Diagram;
};

// Every line of the page text that contains "fig" (any case), plus the three lines
// after it, joined with real newlines as the regex sees them.
nlohmann::json fig_lines(fz_context* ctx, fz_document* doc, int page) {
  nlohmann::json lines = nlohmann::json::array();
  try {
    Attached att(ctx, doc, page);
    DiagramTextProbe probe(page, att);
    evaluate_capabilities_if_any(probe, att);

    std::vector<std::string> all;
    std::string line;
    for (char c : probe.compressed_text) {
      if (c == '\n') {
        all.push_back(line);
        line.clear();
      } else {
        line.push_back(c);
      }
    }
    for (size_t i = 0; i < all.size(); ++i) {
      std::string lower = all[i];
      std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c) { return std::tolower(c); });
      if (lower.find("fig") == std::string::npos)
        continue;
      std::string context = all[i];
      for (size_t j = i + 1; j < all.size() && j <= i + 3; ++j)
        context += "\n" + all[j];
      lines.push_back(context);
    }
  } catch (const std::exception& e) {
    lines.push_back(std::string("exception: ") + e.what());
  }
  return lines;
}

} // namespace

class PageSweep : public ::testing::Test {
protected:
  fz_context* ctx = nullptr;
  fz_document* doc = nullptr;

  void SetUp() override {
    std::filesystem::path pdf_path = TEST_PDF_PATH;
    if (!std::filesystem::exists(pdf_path)) {
      GTEST_SKIP() << "Test PDF not found at: " << pdf_path;
    }
    ctx = fz_new_context(NULL, NULL, FZ_STORE_UNLIMITED);
    ASSERT_NE(ctx, nullptr) << "Failed to create MuPDF context";
    bind_current_context(ctx);
    fz_try(ctx) {
      fz_register_document_handlers(ctx);
      doc = fz_open_document(ctx, pdf_path.string().c_str());
      if (!doc)
        fz_throw(ctx, FZ_ERROR_GENERIC, "Failed to open document");
    }
    fz_catch(ctx) { FAIL() << "MuPDF error: " << fz_caught_message(ctx); }
  }

  void TearDown() override {
    if (doc && ctx) {
      fz_drop_document(ctx, doc);
      doc = nullptr;
    }
    if (ctx) {
      bind_current_context(nullptr);
      fz_drop_context(ctx);
      ctx = nullptr;
    }
  }
};

TEST_F(PageSweep, DISABLED_DumpAllPages) {
  const char* env_out = std::getenv("PAGE_SWEEP_OUT");
  const std::string output_path = env_out ? env_out : "page_sweep.json";

  nlohmann::json pages = nlohmann::json::object();
  for (int page = SWEEP_FIRST_PAGE; page <= SWEEP_LAST_PAGE; ++page) {
    pages[std::to_string(page)] = {
        {"chapter", run_object<Chapter>(ctx, doc, page)}, {"subchapter", run_object<SubChapter>(ctx, doc, page)},
        {"diagram", run_object<Diagram>(ctx, doc, page)}, {"datatable", run_object<DataTable>(ctx, doc, page)},
        {"fig_lines", fig_lines(ctx, doc, page)},
    };
  }

  std::ofstream out(output_path);
  ASSERT_TRUE(out.is_open()) << "Could not open output file: " << output_path;
  out << pages.dump(1);
  GTEST_LOG_(INFO) << "Wrote sweep of pages " << SWEEP_FIRST_PAGE << "-" << SWEEP_LAST_PAGE << " to " << output_path;
}
