#pragma once

#include "generated/fz_bindings.hpp"
#include <mupdf/fitz.h>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

inline thread_local fz_context *current_context = nullptr;
inline void bind_current_context(fz_context *to) {
    current_context = to;
}

class FzError : public std::runtime_error {
  public:
    FzError(int code, const char *msg) : std::runtime_error(msg), code(code) {}

    int code; // fz_caught(): FZ_ERROR_MEMORY, FZ_ERROR_SYNTAX, ...
};

template <class Fn, class... Args>
auto fz_call(fz_context *ctx, Fn fn, Args &&...args)
    -> std::invoke_result_t<Fn, fz_context *, Args &&...> {
    using R = std::invoke_result_t<Fn, fz_context *, Args &&...>;

    if constexpr (std::is_void_v<R>) {
        fz_try(ctx) {
            fn(ctx, std::forward<Args>(args)...);
        }
        fz_catch(ctx) {
            throw FzError(fz_caught(ctx), fz_caught_message(ctx));
        }
    } else {
        R result{};
        fz_var(result);

        fz_try(ctx) {
            result = fn(ctx, std::forward<Args>(args)...);
        }
        fz_catch(ctx) {
            throw FzError(fz_caught(ctx), fz_caught_message(ctx));
        }

        return result;
    }
}

struct FzOwnedResource {
    virtual ~FzOwnedResource() = default;
};

struct PdfText;

template <class T, void (*Drop)(fz_context *, T *), FzBinding bound_to>
class FzOwned : public FzOwnedResource {
    friend class AttachedAllocator;
    friend class Attached;
    friend std::vector<PdfText> extract_text(fz_context *, fz_page *, uint32_t);
    template <class>
    friend class KeptResource;
    // Tests only: defined in tests/fz_owned_test_access.hpp, never in the library.
    friend struct FzOwnedTestAccess;

  public:
    using element_type = T;

    ~FzOwned() {
        reset();
    }

    FzOwned(const FzOwned &) = delete;
    FzOwned &operator=(const FzOwned &) = delete;

    FzOwned(FzOwned &&o) noexcept : owned(std::exchange(o.owned, nullptr)) {}

    FzOwned &operator=(FzOwned &&rhs) noexcept {
        if (this != &rhs) {
            reset();
            owned = std::exchange(rhs.owned, nullptr);
        }
        return *this;
    }

    T *get() const noexcept {
        return owned;
    }

    explicit operator bool() const noexcept {
        return owned != nullptr;
    }

    [[nodiscard]]
    T *release() noexcept {
        return std::exchange(owned, nullptr);
    }

  private:
    FzOwned() noexcept = default;
    FzOwned(T *owned) noexcept : owned(owned) {}
    // The passed in ctx is a clone of [current_context] created on the rust end when either classify or extract are called.
    template <class New, class... Args>
    static FzOwned make(fz_context *ctx, New new_fn, Args &&...args) {
        static_assert(
            std::is_invocable_v<New, fz_context *, Args &&...>,
            "constructor is not callable with these arguments - note that ctx is "
            "injected automatically, so don't pass it yourself");

        static_assert(
            std::is_same_v<std::invoke_result_t<New, fz_context *, Args &&...>,
                           T *>,
            "constructor must return T* for this FzOwned specialisation");

        return FzOwned{fz_call(ctx, new_fn, std::forward<Args>(args)...)};
    }

    void reset() {
        if (owned) {
            if (!current_context) {
                throw std::runtime_error("No bound context!");
            }

            Drop(current_context, owned);
        }
        owned = nullptr;
    }

    T *owned = nullptr;
};

/// A resource which is ContextBound, or in other terms implements Send.
template <class T>
class KeptResource {
    static_assert(fz_binding_v<typename T::element_type> == FzBinding::Context, "KeptResource<T> only holds context-bound MuPDF objects, not document-bound objects.");

  public:
    KeptResource(T owned) : owned(std::move(owned)) {}
    KeptResource() noexcept = default;

    typename T::element_type* get() const noexcept {
        return owned.get();
    }

    explicit operator bool() const noexcept {
        return static_cast<bool>(owned);
    }

  private:
    T owned;
};
