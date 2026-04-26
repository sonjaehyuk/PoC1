use crate::auth::UserSessionView;
use crate::catalog::GameSummary;
use askama::Template;
use serde_json::to_string;

#[derive(Template)]
#[template(path = "home.html")]
pub struct HomeTemplate<'a> {
    pub games: &'a [GameSummary],
    pub user: UserSessionView,
}

impl<'a> HomeTemplate<'a> {
    pub fn from_games(games: &'a [GameSummary], user: UserSessionView) -> Self {
        Self { games, user }
    }
}

#[derive(Template)]
#[template(path = "game.html")]
pub struct GamePageTemplate<'a> {
    pub game: &'a GameSummary,
    pub user: UserSessionView,
    pub can_play: bool,
    pub allowed_external_origins_json: String,
    pub external_access_requires_consent: bool,
}

impl<'a> GamePageTemplate<'a> {
    pub fn from_game(game: &'a GameSummary, user: UserSessionView) -> Self {
        let can_play = !game.login_required || user.logged_in;
        let external_access_requires_consent = !game.allowed_external_origins.is_empty();

        Self {
            game,
            user,
            can_play,
            allowed_external_origins_json: to_string(&game.allowed_external_origins)
                .unwrap_or_else(|_| "[]".to_owned()),
            external_access_requires_consent,
        }
    }
}
