use crate::app::AppState;
use crate::templates::{GamePageTemplate, HomeTemplate};
use actix_web::error::ErrorInternalServerError;
use actix_web::{HttpResponse, Result, get, web};
use askama::Template;

pub fn configure(cfg: &mut web::ServiceConfig) {
    cfg.service(home).service(game_page);
}

#[get("/")]
async fn home(state: web::Data<AppState>) -> Result<HttpResponse> {
    let template = HomeTemplate::from_games(state.games());
    let body = template.render().map_err(ErrorInternalServerError)?;

    Ok(HttpResponse::Ok()
        .content_type("text/html; charset=utf-8")
        .body(body))
}

#[get("/games/{slug}")]
async fn game_page(state: web::Data<AppState>, slug: web::Path<String>) -> Result<HttpResponse> {
    let Some(game) = state.game_by_slug(slug.as_str()) else {
        return Ok(HttpResponse::NotFound().body("game not found"));
    };

    let template = GamePageTemplate::from_game(game);
    let body = template.render().map_err(ErrorInternalServerError)?;

    Ok(HttpResponse::Ok()
        .content_type("text/html; charset=utf-8")
        .body(body))
}
