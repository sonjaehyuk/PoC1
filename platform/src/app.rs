use crate::catalog::GameSummary;

pub struct AppState {
    games: Vec<GameSummary>,
}

impl AppState {
    pub fn new(games: Vec<GameSummary>) -> Self {
        Self { games }
    }

    pub fn games(&self) -> &[GameSummary] {
        &self.games
    }

    pub fn game_by_slug(&self, slug: &str) -> Option<&GameSummary> {
        self.games.iter().find(|game| game.slug == slug)
    }
}
