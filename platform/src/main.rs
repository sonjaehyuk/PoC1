mod app;
mod catalog;
mod routes;
mod templates;

use actix_files::Files;
use actix_web::{App, HttpServer, web};
use app::AppState;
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
    let state = web::Data::new(AppState::new(sample_games()));

    HttpServer::new(move || {
        App::new()
            .app_data(state.clone())
            .service(Files::new("/static/platform", "platform/static"))
            .service(Files::new("/static/games/game1", "game1"))
            .configure(routes::configure)
    })
    .bind(("127.0.0.1", port))?
    .run()
    .await
}
