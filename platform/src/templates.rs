use crate::catalog::GameSummary;
use askama::Template;

#[derive(Template)]
#[template(path = "home.html")]
pub struct HomeTemplate<'a> {
    pub games: &'a [GameSummary],
}

impl<'a> HomeTemplate<'a> {
    pub fn from_games(games: &'a [GameSummary]) -> Self {
        Self { games }
    }
}

#[derive(Template)]
#[template(path = "game.html")]
pub struct GamePageTemplate<'a> {
    pub game: &'a GameSummary,
}

impl<'a> GamePageTemplate<'a> {
    pub fn from_game(game: &'a GameSummary) -> Self {
        Self { game }
    }
}
