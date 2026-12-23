# AI Log

A running record of code written by Claude (Claude Code) in this repository,
kept alongside [AIUsage.md](AIUsage.md). It only covers code the AI actually
wrote. Advice, reviews and code I wrote myself are not logged here.

Newest entries first. Format:

```
## YYYY-MM-DD: short title
- Files: paths touched
- What: 1–3 lines on what was written or changed
- Why: deadline / boilerplate / tests / tooling (see AIUsage criteria)
- Later: (optional) "rewritten by me on YYYY-MM-DD", etc.
```

---

## 2026-12-21: Ground truth fixes for OCR-garbled tables and a displaced record-of-mods page
- Files: `tools/visualizer/build_groundtruth.py`, `tools/visualizer/static/groundtruth.js` (regenerated)
- What: a datatable is recognised by "stock" alone, since OCR garbles "DMC" (pages 135, 457, 1277 were marked
  diagram). An uppercase "RECORD OF MODIFICATIONS" page is "unknown" wherever it falls (791, after an extra blank
  page). Regenerated: exactly those 4 pages changed.
- Why: tooling (goal 1: an accurate score)

## 2026-12-21: Diagram accepts garbled captions and the illustration reference
- Files: `examples/{diagram.hpp,diagram.cpp}`, `examples/tests/test_page_regressions.cpp`
- What: the figure regex also matches "F1g", "f\9" and "F. N", and after a number skips up to two letterless
  lines to the caption. A second signal, the "C267/…" illustration reference, is enough on its own. The extract
  payload gains `drawing_ref` (null when absent); caption defaults to "". 4 regression tests. Page sweep: 25 more
  real diagrams accepted, no other page changed.
- Choices (both signals, C267-specific reference, the payload field) were mine; the code is Claude's.
- Why: deadline (goal 1)

## 2026-11-26: Example objects fixed against the page sweep
- Files: `pdf_classifier_lib/string_utils.cpp`, `examples/{table.cpp,table.hpp,diagram.cpp,diagram.hpp,chapter.cpp,
  subchapter.cpp,subchapter.hpp}`, `examples/tests/test_page_regressions.cpp` (new), `examples/tests/test_diagram.cpp`
  (comment), `examples/tests/CMakeLists.txt`
- What: text is encoded as UTF-8 (`fz_runetochar`) instead of one byte per character, in the lib and in
  `extract_text_from_cell`. Diagram's figure regex accepts the OCR variants and its chapter-text check is gone.
  DataTable's classify runs column detection (`calc_column_boundaries` now clears first). Chapter's font size is
  checked as one range. SubChapter needs a run starting with "CHAPTER" and joins split numbers. 12 regression tests.
  Choices (where each fix goes, which checks to drop/add) were mine; the code is Claude's.
- Why: deadline (goal 1)

## 2026-11-26: Page sweep diagnostic test
- Files: `examples/tests/test_page_sweep.cpp` (new), `examples/tests/CMakeLists.txt`
- What: disabled gtest (`PageSweep.DISABLED_DumpAllPages`) that runs every object's classify and extract on
  pages 44–1276 and writes the results to JSON (`PAGE_SWEEP_OUT`), plus the figure-text lines it matched against,
  for comparing against the ground truth.
- Why: tooling (goal 1: find why pages fail)

## 2026-11-24: DataTable tests pass an stext page to extract_cells()
- Files: `examples/tests/test_table.cpp`
- What: `stext_of(att)` helper builds the page via `att.allocate<FzSTextPage>`; the four
  `extract_cells()` calls now take it, following the new `extract_cells(const fz_stext_page*)`.
- Why: tests (DataTable no longer keeps its stext page)

## 2026-11-24: DEFINE_OBJECT passes user failure reasons through unchanged
- Files: `pdf_classifier_lib/object.hpp`
- What: removed the "... failed (non-exception): " prefix from the classify/extract failure
  paths (2 lines). The try/catch and the exception-path prefixes are mine.
- Why: tests (`DefineObjectTest` expects the user's reason verbatim)

## 2026-11-24: colordoc moved onto DEFINE_OBJECT and lib result types
- Files: `tools/colordoc/{classes.hpp,classes.cpp,color_page.hpp,color_page.cpp,main.py,CMakeLists.txt}`,
  `tools/colordoc/tests/{test_color_page.cpp,colordoc_fixture.hpp,CMakeLists.txt}`,
  `examples/CMakeLists.txt`, `examples/tests/CMakeLists.txt`
- What: ColorPage returns `ClassificationResult` (no leaked `Result*`, no uninitialised members);
  the four classes take `(page, Attached&)`, keep their sample for extract, and register with
  `DEFINE_OBJECT`; schema uses `.cpp_class()`. Dropped `${CMAKE_INSTALL_PREFIX}/include` from the
  user/test include paths so the stale installed lib headers stop shadowing the source ones.
- Why: deadline (goal 2; the include fix also unblocks the goal 1 build)

## 2026-11-24: lib tests and colordoc follow the FzOwned lock
- Files: `pdf_classifier_lib/wrappers.hpp` (one `friend struct FzOwnedTestAccess;` line),
  `pdf_classifier_lib/tests/fz_owned_test_access.hpp` (new), `pdf_classifier_lib/tests/test_wrappers.cpp`,
  `pdf_classifier_lib/tests/test_string_utils.cpp`, `pdf_classifier_lib/tests/test_object.cpp`,
  `tools/colordoc/color_page.cpp`
- What: tests reach FzOwned's private ctor/`make()`/`reset()` through the test-only friend; added
  compile-time checks that user code can't; `FzBinding` arg on test types; `TestObject` takes
  `(page, Attached&)`. colordoc `sample()` renders once via `att.allocate<FzPixmap>` (was rendering
  twice and leaking the first pixmap).
- Why: tests (PR #26 lock broke them) / deadline (goal 2)

## 2026-11-19: MuPDF binding tags + generated wrappers (commit `9bf2df5`)
- Files: `pdf_classifier_lib/codegen/gen_fz_wrappers.py`, `pdf_classifier_lib/codegen/fz_tags.toml`,
  `pdf_classifier_lib/generated/fz_bindings.hpp`, `pdf_classifier_lib/generated/fz_wrappers.hpp`,
  `pdf_classifier_lib/CMakeLists.txt` (installs the two generated headers)
- What: generator reads the MuPDF 1.26.12 headers and the tag table, writes `FzBinding` /
  `fz_binding_of<T>` and one wrapper alias per drop function. 30 Context, 23 Document, 4 uncertain,
  16 non-standard drop functions skipped; each tag cites file:line evidence that the generator
  re-checks. Tags came from a scripted reachability analysis plus manual review of unresolved
  `void*` fields. The tag rule, the FzOwned binding parameter and KeptResource are mine.
- Why: deadline
- Later: first logged in `pdf_classifier_lib/AIUsage.md`; moved here 2026-11-24.
