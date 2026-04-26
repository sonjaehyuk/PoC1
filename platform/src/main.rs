use weproto::{ConsentState, RuntimeCapability};

fn main() {
    let capabilities = [
        RuntimeCapability::TemporaryStorage,
        RuntimeCapability::FetchWithConsent,
    ];

    println!("platform bootstrap");
    println!("consent state: {:?}", ConsentState::Unknown);
    println!("capabilities: {:?}", capabilities);
}
