use crate::auth::UserSessionView;
use crate::catalog::GameSummary;
use askama::Template;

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
}

impl<'a> GamePageTemplate<'a> {
    pub fn from_game(game: &'a GameSummary, user: UserSessionView) -> Self {
        let can_play = !game.login_required || user.logged_in;

        Self {
            game,
            user,
            can_play,
        }
    }
}
