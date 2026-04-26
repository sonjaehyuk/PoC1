use crate::app::AppState;
use crate::auth::{ensure_user_session, fake_login, fake_logout};
use crate::templates::{GamePageTemplate, HomeTemplate};
use actix_session::Session;
use actix_web::error::ErrorInternalServerError;
use actix_web::{HttpResponse, Result, get, post, web};
use askama::Template;
use serde::Deserialize;

#[derive(Deserialize)]
struct ReturnToForm {
    return_to: Option<String>,
}

pub fn configure(cfg: &mut web::ServiceConfig) {
    cfg.service(home)
        .service(game_page)
        .service(login)
        .service(logout);
}

#[get("/")]
async fn home(state: web::Data<AppState>, session: Session) -> Result<HttpResponse> {
    let user = ensure_user_session(&session)?;
    let template = HomeTemplate::from_games(state.games(), user);
    let body = template.render().map_err(ErrorInternalServerError)?;

    Ok(HttpResponse::Ok()
        .content_type("text/html; charset=utf-8")
        .body(body))
}

#[get("/games/{slug}")]
async fn game_page(
    state: web::Data<AppState>,
    slug: web::Path<String>,
    session: Session,
) -> Result<HttpResponse> {
    let Some(game) = state.game_by_slug(slug.as_str()) else {
        return Ok(HttpResponse::NotFound().body("game not found"));
    };

    let user = ensure_user_session(&session)?;
    let template = GamePageTemplate::from_game(game, user);
    let body = template.render().map_err(ErrorInternalServerError)?;

    Ok(HttpResponse::Ok()
        .content_type("text/html; charset=utf-8")
        .body(body))
}

#[post("/session/login")]
async fn login(session: Session, form: web::Form<ReturnToForm>) -> Result<HttpResponse> {
    fake_login(&session)?;

    Ok(HttpResponse::SeeOther()
        .append_header(("Location", sanitize_return_to(form.return_to.as_deref())))
        .finish())
}

#[post("/session/logout")]
async fn logout(session: Session, form: web::Form<ReturnToForm>) -> Result<HttpResponse> {
    fake_logout(&session);

    Ok(HttpResponse::SeeOther()
        .append_header(("Location", sanitize_return_to(form.return_to.as_deref())))
        .finish())
}

fn sanitize_return_to(value: Option<&str>) -> String {
    match value {
        Some(path) if path.starts_with("/games/") || path == "/" => path.to_owned(),
        _ => "/".to_owned(),
    }
}
