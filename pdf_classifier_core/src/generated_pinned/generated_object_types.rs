pub const OBJECT_COUNT: u8 = 5;
#[repr(u8)]
#[derive(Clone, Copy, Debug, PartialEq, Eq, Hash)]
pub enum KnownObject {
    UNKNOWN = 0,
    CHAPTER = 1,
    SUBCHAPTER = 2,
    DIAGRAM = 3,
    DATATABLE = 4,
}
impl KnownObject {
    #[inline]
    pub const fn has_children(&self) -> bool {
        match self {
            KnownObject::UNKNOWN => false,
            KnownObject::CHAPTER => true,
            KnownObject::SUBCHAPTER => true,
            KnownObject::DIAGRAM => false,
            KnownObject::DATATABLE => false,
        }
    }

    #[inline]
    pub const fn has_pair(&self) -> bool {
        match self {
            KnownObject::UNKNOWN => false,
            KnownObject::CHAPTER => false,
            KnownObject::SUBCHAPTER => false,
            KnownObject::DIAGRAM => true,
            KnownObject::DATATABLE => true,
        }
    }

    #[inline]
    pub const fn is_first_in_pair(&self) -> bool {
        match self {
            KnownObject::UNKNOWN => false,
            KnownObject::CHAPTER => false,
            KnownObject::SUBCHAPTER => false,
            KnownObject::DIAGRAM => true,
            KnownObject::DATATABLE => false,
        }
    }

    #[inline]
    pub const fn is_second_in_pair(&self) -> bool {
        match self {
            KnownObject::UNKNOWN => false,
            KnownObject::CHAPTER => false,
            KnownObject::SUBCHAPTER => false,
            KnownObject::DIAGRAM => false,
            KnownObject::DATATABLE => true,
        }
    }
}
impl std::fmt::Display for KnownObject {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        match self {
            KnownObject::UNKNOWN => write!(f, "unknown"),
            KnownObject::CHAPTER => write!(f, "chapter"),
            KnownObject::SUBCHAPTER => write!(f, "subchapter"),
            KnownObject::DIAGRAM => write!(f, "diagram"),
            KnownObject::DATATABLE => write!(f, "datatable"),
        }
    }
}

#[derive(thiserror::Error, Debug)]
pub enum ObjectCastError {
    #[error(
        "Attempted to cast {0} into a KnownObject, but no object corresponds with said string!"
    )]
    StringCastError(String),

    #[error("Attempted to cast {0} into a KnownObject, but no object holds said discriminant!")]
    UIntCastError(u8),
}

impl TryFrom<&str> for KnownObject {
    type Error = ObjectCastError;

    fn try_from(value: &str) -> Result<Self, Self::Error> {
        match value {
            "unknown" => Ok(KnownObject::UNKNOWN),
            "chapter" => Ok(KnownObject::CHAPTER),
            "subchapter" => Ok(KnownObject::SUBCHAPTER),
            "diagram" => Ok(KnownObject::DIAGRAM),
            "datatable" => Ok(KnownObject::DATATABLE),
            _ => Err(ObjectCastError::StringCastError(value.to_string())),
        }
    }
}

impl TryFrom<u8> for KnownObject {
    type Error = ObjectCastError;

    fn try_from(value: u8) -> Result<Self, Self::Error> {
        if value > OBJECT_COUNT {
            return Err(ObjectCastError::UIntCastError(value));
        }

        Ok(match value {
            0 => Self::UNKNOWN,
            1 => Self::CHAPTER,
            2 => Self::SUBCHAPTER,
            3 => Self::DIAGRAM,
            4 => Self::DATATABLE,
            _ => unreachable!("should've been checked at beginning of try_from"),
        })
    }
}

impl Default for KnownObject {
    fn default() -> Self {
        Self::UNKNOWN
    }
}

impl Into<u8> for KnownObject {
    fn into(self) -> u8 {
        match self {
            Self::UNKNOWN => 0,
            Self::CHAPTER => 1,
            Self::SUBCHAPTER => 2,
            Self::DIAGRAM => 3,
            Self::DATATABLE => 4,
        }
    }
}
