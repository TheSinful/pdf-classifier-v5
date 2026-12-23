#pragma once

#include "./generated/fz_wrappers.hpp"
#include "./string_utils.hpp"
#include "wrappers.hpp"
#include <memory>
#include <mupdf/fitz.h>
#include <vector>

class AttachedAllocator {
  private:
    fz_context *ctx = nullptr;
    std::vector<std::unique_ptr<FzOwnedResource>> resources;

  public:
    template <class Owned, class New, class... Args>
    typename Owned::element_type *allocate(New new_fn, Args &&...args) {
        auto owned = std::make_unique<Owned>(
            Owned::make(ctx, new_fn, std::forward<Args>(args)...));

        auto *raw = owned->get();
        resources.push_back(std::move(owned));
        return raw;
    }

    AttachedAllocator(fz_context *ctx) : ctx(ctx) {}
};

class Attached {
  private:
    fz_context *_ctx = nullptr;
    fz_document *_doc = nullptr;
    FzPage _page;
    uint32_t _page_num = 0;
    AttachedAllocator alloc;

  public:
    explicit Attached(fz_context *ctx, fz_document *doc, uint32_t page)
        : _ctx(ctx), _doc(doc), _page_num(page),
          _page(FzPage::make(ctx, fz_load_page, _doc, page)),
          alloc(AttachedAllocator(ctx)) {}

    fz_context *raw_ctx() const {
        return _ctx;
    }
    fz_document *raw_doc() const {
        return _doc;
    }
    fz_page *raw_page() const {
        return _page.get();
    }
    uint32_t page_num() const {
        return _page_num;
    }

    bool has_image() const {
        return ::has_image(raw_ctx(), raw_page());
    }
    std::vector<PdfText> extract_text() const {
        return ::extract_text(raw_ctx(), raw_page(), page_num());
    }

    /// Create a MuPDF resource owned by this call. The context is injected, the
    /// call is guarded, and the resource is dropped when this Attached dies.
    template <class Owned, class New, class... Args>
    typename Owned::element_type *allocate(New new_fn, Args &&...args) {
        return alloc.allocate<Owned>(new_fn, std::forward<Args>(args)...);
    }

    /// Create a MuPDF resource which is safe to be kept by the caller. 
    /// Said resources must be ContextBound (see fz_wrappers.hpp) which is guaranteed statically.
    /// You can understand by knowing that [KeptResource] implements [Send] (the Rust trait) 
    /// and can therefore can be guaranteed to be safely moved across classification to extraction. 
    template <class Owned, class New, class... Args>
    KeptResource<Owned> allocate_kept(New new_fn, Args &&...args) {
        return KeptResource<Owned>(Owned::make(_ctx, new_fn, std::forward<Args>(args)...));
    }
};
