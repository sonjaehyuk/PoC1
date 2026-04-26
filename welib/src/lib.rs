use weproto::{ConsentState, RuntimeCapability};

pub fn supported_capabilities() -> &'static [RuntimeCapability] {
    &[
        RuntimeCapability::TemporaryStorage,
        RuntimeCapability::LoginStatus,
        RuntimeCapability::FetchWithConsent,
    ]
}

pub fn default_consent_state() -> ConsentState {
    ConsentState::Unknown
}

#[unsafe(no_mangle)]
pub extern "C" fn welib_console_hello() {
    println!("hello world from welib");
}
