#ifndef TEST_PDF_PATH
#error "TEST_PDF_PATH was not defined!"
#endif

// Pages of the test document that used to be misclassified or failed extract.
// Each test names the page and what used to go wrong on it.

#include "chapter.hpp"
#include "classify_helpers.hpp"
#include "diagram.hpp"
#include "subchapter.hpp"
#include "table.hpp"
#include <filesystem>
#include <gtest/gtest.h>
#include <mupdf/fitz.h>

class PageRegressionFixture : public ::testing::Test {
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

  // Classify `page` as T the way the engine does. Returns the failure reason, or "" on success.
  template <class T> std::string classify_reason(int page) {
    Attached att(ctx, doc, page);
    T obj(page, att);
    ClassificationResult res = classify_like_engine(obj, att);
    return res.is_ok() ? "" : res.failure();
  }

  // Classify then extract `page` as T, with a fresh Attached for extract as DEFINE_OBJECT does.
  // Returns the extract failure reason, or "" on success; fails the test if classify fails.
  template <class T> std::string extract_reason(int page) {
    std::unique_ptr<T> obj;
    {
      Attached att(ctx, doc, page);
      obj = std::make_unique<T>(page, att);
      ClassificationResult res = classify_like_engine(*obj, att);
      if (!res.is_ok()) {
        ADD_FAILURE() << "classify failed on page " << page << ": " << res.failure();
        return res.failure();
      }
    }
    Attached att(ctx, doc, page);
    ExtractionResult res = obj->extract(att);
    return res.is_ok() ? "" : res.failure();
  }
};

// Text was built one byte per character, so U+00B7 became a lone 0xB7 byte and
// the JSON payload threw "invalid UTF-8 byte".
TEST_F(PageRegressionFixture, DataTableExtractKeepsNonAsciiText) { EXPECT_EQ(extract_reason<DataTable>(110), ""); }

TEST_F(PageRegressionFixture, DiagramExtractKeepsNonAsciiCaption) { EXPECT_EQ(extract_reason<Diagram>(649), ""); }

// Figure text variants the old "Fig N: caption" regex rejected.
TEST_F(PageRegressionFixture, DiagramAcceptsOcrFigureText) {
  for (int page : {50 /* "Fig 3<?> E" */, 100 /* "Fig 1 : x" */, 149 /* "Fig <?>1: x" */, 1247 /* "Fig 1' x" */})
    EXPECT_EQ(classify_reason<Diagram>(page), "") << "page " << page;
}

TEST_F(PageRegressionFixture, DiagramAcceptsMissingFigureNumber) {
  Attached att(ctx, doc, 265); // "Fig?: Hubs"
  Diagram d(265, att);
  ASSERT_TRUE(classify_like_engine(d, att).is_ok());
  EXPECT_EQ(d.fig_num, 0);
  EXPECT_NE(d.caption.find("Hubs"), std::string::npos) << d.caption;
}

// Page 143 has a figure caption but its text has no "Chapter"; the dropped
// chapter-text check used to reject it.
TEST_F(PageRegressionFixture, DiagramNoLongerNeedsChapterText) { EXPECT_EQ(classify_reason<Diagram>(143), ""); }

// Datatables label their key column with a bare "Fig N", which must not count as a caption.
TEST_F(PageRegressionFixture, DiagramRejectsDatatableFigLabel) { EXPECT_NE(classify_reason<Diagram>(47), ""); }

// OCR misread "Fig" itself, or pushed the caption past a line holding only a digit.
// These pages were decided UNKNOWN; each case checks the caption that is read now.
TEST_F(PageRegressionFixture, DiagramAcceptsGarbledFigWord) {
  struct Case {
    int page;
    int fig_num;
    const char* caption_part;
  };
  for (Case c : {Case{169, 3, "Extension"} /* "F.\n3· Extension cas" */,
                 Case{560, 7, "rear ventilation"} /* "Fig\n7·\n0\ny, rear ventilation" */,
                 Case{894, 4, "veh"} /* "f\9\n4: W\ndoW, veh\cu\ar" */}) {
    Attached att(ctx, doc, c.page);
    Diagram d(c.page, att);
    ClassificationResult res = classify_like_engine(d, att);
    ASSERT_TRUE(res.is_ok()) << "page " << c.page << ": " << res.failure();
    EXPECT_EQ(d.fig_num, c.fig_num) << "page " << c.page;
    EXPECT_NE(d.caption.find(c.caption_part), std::string::npos) << "page " << c.page << ": " << d.caption;
  }
}

// Page 1130's caption is unreadable ("f:•\ntg\n6·"); only the illustration
// reference, with its slash read as "1", identifies it.
TEST_F(PageRegressionFixture, DiagramAcceptsDrawingReferenceAlone) {
  Attached att(ctx, doc, 1130);
  Diagram d(1130, att);
  ClassificationResult res = classify_like_engine(d, att);
  ASSERT_TRUE(res.is_ok()) << res.failure();
  EXPECT_EQ(d.drawing_ref, "C2671344");
  EXPECT_EQ(d.fig_num, 0);
  EXPECT_EQ(d.caption, "");
}

TEST_F(PageRegressionFixture, DiagramExtractIncludesDrawingRef) {
  std::unique_ptr<Diagram> d;
  {
    Attached att(ctx, doc, 169);
    d = std::make_unique<Diagram>(169, att);
    ASSERT_TRUE(classify_like_engine(*d, att).is_ok());
  }
  Attached att(ctx, doc, 169);
  ExtractionResult res = d->extract(att);
  ASSERT_TRUE(res.is_ok()) << res.failure();
  nlohmann::json payload = nlohmann::json::parse(res.data());
  EXPECT_EQ(payload["drawing_ref"], "C267/43");
  EXPECT_EQ(payload["fig_num"], 3);
}

// Datatable labels the looser figure-word matching must still reject:
// "Fig.8\nDMC" (no caption after the number) and "F.ront" ("F." with no number).
TEST_F(PageRegressionFixture, DiagramRejectsLooseFigLookalikes) {
  for (int page : {563, 1176})
    EXPECT_NE(classify_reason<Diagram>(page), "") << "page " << page;
}

// DataTable's classify used to pass any page of the right height.
TEST_F(PageRegressionFixture, DataTableRejectsNonTablePages) {
  for (int page : {50 /* diagram */, 52 /* subchapter */, 44 /* chapter */})
    EXPECT_NE(classify_reason<DataTable>(page), "") << "page " << page;
}

TEST_F(PageRegressionFixture, DataTableStillAcceptsTables) {
  for (int page : {47, 110, 1248})
    EXPECT_EQ(classify_reason<DataTable>(page), "") << "page " << page;
}

// Column detection now runs in classify and again in extract_cells; the columns must not double.
TEST_F(PageRegressionFixture, DataTableColumnsNotDuplicatedAfterClassify) {
  Attached att(ctx, doc, 1248);
  DataTable dt(1248, att);
  ASSERT_TRUE(classify_like_engine(dt, att).is_ok());
  fz_stext_options opts = {};
  fz_stext_page* stext = att.allocate<FzSTextPage>(fz_new_stext_page_from_page, att.raw_page(), &opts);
  std::vector<TableCellKind> after_classify = dt.extract_cells(stext);

  Attached fresh_att(ctx, doc, 1248);
  DataTable fresh(1248, fresh_att);
  fz_stext_page* fresh_stext = fresh_att.allocate<FzSTextPage>(fz_new_stext_page_from_page, fresh_att.raw_page(), &opts);
  EXPECT_EQ(after_classify.size(), fresh.extract_cells(fresh_stext).size());
}

// The 10.7pt heading fell between the two "bound +/- tolerance" windows.
TEST_F(PageRegressionFixture, ChapterAcceptsHeadingBetweenSizeBounds) {
  for (int page : {191, 376, 1192})
    EXPECT_EQ(classify_reason<Chapter>(page), "") << "page " << page;
}

// OCR split the number: "CHAPTER 2-1 0-3" is 2-10-3.
TEST_F(PageRegressionFixture, SubChapterJoinsSplitNumber) {
  Attached att(ctx, doc, 481);
  SubChapter sub(481, att);
  ASSERT_TRUE(classify_like_engine(sub, att).is_ok());
  EXPECT_EQ(sub.subchapter_number, "2-10-3");
}

// Datatables that cross-reference a chapter ("REFER TO CHAPTER", "SEE CHAPTER 2-12-30").
TEST_F(PageRegressionFixture, SubChapterRejectsCrossReferences) {
  for (int page : {904, 1083})
    EXPECT_NE(classify_reason<SubChapter>(page), "") << "page " << page;
}
