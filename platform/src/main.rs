mod app;
mod auth;
mod catalog;
mod routes;
mod templates;

use actix_files::Files;
use actix_session::{SessionMiddleware, storage::CookieSessionStore};
use actix_web::{App, HttpServer, web};
use app::AppState;
use auth::session_key_from_env;
use catalog::sample_games;
use dotenvy::dotenv;
use std::env;
use std::io;

#[actix_web::main]
async fn main() -> io::Result<()> {
    dotenv().ok();

    let port = env::var("PORT")
        .ok()
        .and_then(|value| value.parse::<u16>().ok())
        .unwrap_or(7975);
    let session_key = session_key_from_env();
    let state = web::Data::new(AppState::new(sample_games()));

    HttpServer::new(move || {
        App::new()
            .app_data(state.clone())
            .wrap(
                SessionMiddleware::builder(CookieSessionStore::default(), session_key.clone())
                    .cookie_secure(false)
                    .cookie_name("poc1-session".to_owned())
                    .build(),
            )
            .service(Files::new("/static/platform", "platform/static"))
            .service(Files::new("/static/games/game1", "game1"))
            .configure(routes::configure)
    })
    .bind(("127.0.0.1", port))?
    .run()
    .await
}
