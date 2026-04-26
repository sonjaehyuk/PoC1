#[derive(Clone)]
pub struct GameSummary {
    pub slug: &'static str,
    pub title: &'static str,
    pub tagline: &'static str,
    pub iframe_src: &'static str,
    pub login_required: bool,
    pub export_permission_required: bool,
}

pub fn sample_games() -> Vec<GameSummary> {
    vec![GameSummary {
        slug: "game1",
        title: "Game 1",
        tagline: "raylib + welib integration playground",
        iframe_src: "/static/games/game1/index.html",
        login_required: false,
        export_permission_required: true,
    }]
}
