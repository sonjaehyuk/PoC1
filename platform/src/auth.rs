use actix_session::Session;
use actix_web::error::ErrorInternalServerError;
use actix_web::{Error, cookie::Key};
use std::env;
use uuid::Uuid;

const VISITOR_ID_KEY: &str = "visitor_id";
const ACCOUNT_ID_KEY: &str = "account_id";

#[derive(Clone)]
pub struct UserSessionView {
    pub visitor_id: String,
    pub account_id: String,
    pub logged_in: bool,
    pub session_kind: &'static str,
}

pub fn session_key_from_env() -> Key {
    if let Ok(value) = env::var("SESSION_SIGNING_KEY") {
        let bytes = value.as_bytes();
        if bytes.len() >= 64 {
            return Key::from(bytes);
        }
    }

    Key::generate()
}

pub fn ensure_user_session(session: &Session) -> Result<UserSessionView, Error> {
    let visitor_id = match session
        .get::<String>(VISITOR_ID_KEY)
        .map_err(ErrorInternalServerError)?
    {
        Some(existing) => existing,
        None => {
            let generated = Uuid::new_v4().to_string();
            session
                .insert(VISITOR_ID_KEY, &generated)
                .map_err(ErrorInternalServerError)?;
            generated
        }
    };

    let account_id = session
        .get::<String>(ACCOUNT_ID_KEY)
        .map_err(ErrorInternalServerError)?
        .unwrap_or_else(|| format!("guest-{}", &visitor_id[..8]));

    let logged_in = session
        .get::<bool>("logged_in")
        .map_err(ErrorInternalServerError)?
        .unwrap_or(false);

    Ok(UserSessionView {
        visitor_id,
        account_id,
        logged_in,
        session_kind: if logged_in {
            "Signed In"
        } else {
            "Guest Session"
        },
    })
}

pub fn fake_login(session: &Session) -> Result<UserSessionView, Error> {
    let current = ensure_user_session(session)?;
    let account_id = format!("user-{}", &current.visitor_id[..8]);

    session
        .insert("logged_in", true)
        .map_err(ErrorInternalServerError)?;
    session
        .insert(ACCOUNT_ID_KEY, &account_id)
        .map_err(ErrorInternalServerError)?;

    Ok(UserSessionView {
        visitor_id: current.visitor_id,
        account_id,
        logged_in: true,
        session_kind: "Signed In",
    })
}

pub fn fake_logout(session: &Session) {
    session.purge();
}
