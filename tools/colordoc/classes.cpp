#include "classes.hpp"
#include <nlohmann/json.hpp>

/// Every class classifies identically: render the page, demand its color.
/// The sampled color stays on the object, which is the shared payload, so the
/// matching extract does not have to render a second time.
ClassificationResult ColorObject::classify(Attached &att)
{
    return sample_.expect(att, expected_, name_);
}

ExtractionResult ColorObject::extract(Attached &att)
{
    if (!sample_.is_sampled())
    {
        return ExtractionResult::fail("extract ran without a successful classify");
    }

    const Rgb c = sample_.color;
    return ExtractionResult::ok(nlohmann::json{
        {"page", att.page_num()},
        {"class", name_},
        {"rgb", {static_cast<int>(c.r), static_cast<int>(c.g), static_cast<int>(c.b)}},
    });
}
