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
    vec![
        GameSummary {
            slug: "game1-open",
            title: "Game 1 Open",
            tagline: "raylib + welib integration playground for guest users",
            iframe_src: "/static/games/game1/dist/index.html",
            login_required: false,
            export_permission_required: true,
        },
        GameSummary {
            slug: "game1-members",
            title: "Game 1 Members",
            tagline: "same build, but gated behind a fake login session",
            iframe_src: "/static/games/game1/dist/index.html",
            login_required: true,
            export_permission_required: true,
        },
    ]
}
