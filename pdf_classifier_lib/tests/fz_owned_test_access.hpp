#pragma once

#include "../wrappers.hpp"

#include <utility>

// The one way into FzOwned's private construction path from test code.
//
// FzOwned keeps its default constructor, FzOwned(T*), make() and reset()
// private so user code can only obtain resources through Attached. The
// ownership tests still need to build and reset handles directly, so
// wrappers.hpp names this struct as a friend and only the tests define it.
struct FzOwnedTestAccess
{
    template <class Owned>
    static Owned empty()
    {
        return Owned{};
    }

    template <class Owned>
    static Owned adopt(typename Owned::element_type *raw)
    {
        return Owned{raw};
    }

    template <class Owned, class New, class... Args>
    static Owned make(fz_context *ctx, New new_fn, Args &&...args)
    {
        return Owned::make(ctx, new_fn, std::forward<Args>(args)...);
    }

    template <class Owned>
    static void reset(Owned &owned)
    {
        owned.reset();
    }
};
