#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ConsentState {
    Unknown,
    Granted,
    Denied,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum RuntimeCapability {
    TemporaryStorage,
    LoginStatus,
    FetchWithConsent,
    ExternalDataExport,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct RuntimeHandshake {
    pub game_id: String,
    pub capabilities: Vec<RuntimeCapability>,
}

impl RuntimeHandshake {
    pub fn new(game_id: impl Into<String>, capabilities: Vec<RuntimeCapability>) -> Self {
        Self {
            game_id: game_id.into(),
            capabilities,
        }
    }
}
