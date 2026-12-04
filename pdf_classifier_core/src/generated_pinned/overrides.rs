use crate::constraints::overrides::*;
use crate::generated::generated_object_types::KnownObject;
use std::sync::{LazyLock, Mutex};

pub const OVERRIDES: [&'static dyn Override; 1] = [&BlankAfter {
    config: KnownObject::CHAPTER,
}];

pub static OVERRIDE_STREAMS: LazyLock<[Mutex<Box<dyn OverrideStream>>; 1]> = LazyLock::new(|| {
    [Mutex::new(Box::new(MultiPageHierarchyBreak::new(
        KnownObject::CHAPTER,
        true,
        KnownObject::SUBCHAPTER,
        &[KnownObject::DIAGRAM, KnownObject::DATATABLE],
    )))]
});
