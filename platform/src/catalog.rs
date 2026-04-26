use serde::Deserialize;
use std::fs;
use std::io;
use std::path::Path;

#[derive(Clone)]
pub struct GameSummary {
    pub slug: String,
    pub title: String,
    pub tagline: String,
    pub iframe_src: String,
    pub login_required: bool,
    pub allowed_external_origins: Vec<String>,
}

#[derive(Deserialize)]
struct GameManifest {
    iframe_src: Option<String>,
    allowed_external_origins: Option<Vec<String>>,
    variants: Vec<GameVariantManifest>,
}

#[derive(Deserialize)]
struct GameVariantManifest {
    slug: String,
    title: String,
    tagline: String,
    login_required: bool,
}

pub fn load_games(root: impl AsRef<Path>) -> io::Result<Vec<GameSummary>> {
    let mut games = Vec::new();

    for entry in fs::read_dir(root)? {
        let entry = entry?;
        if !entry.file_type()?.is_dir() {
            continue;
        }

        let game_dir_slug = entry.file_name().to_string_lossy().into_owned();

        let manifest_path = entry.path().join("manifest.toml");
        if !manifest_path.exists() {
            continue;
        }

        let manifest_text = fs::read_to_string(&manifest_path)?;
        let manifest: GameManifest = toml::from_str(&manifest_text).map_err(|error| {
            io::Error::new(
                io::ErrorKind::InvalidData,
                format!("failed to parse {}: {error}", manifest_path.display()),
            )
        })?;

        let iframe_src = manifest
            .iframe_src
            .unwrap_or_else(|| format!("/static/games/{game_dir_slug}/dist/index.html"));
        let allowed_external_origins = manifest.allowed_external_origins.unwrap_or_default();

        for variant in manifest.variants {
            games.push(GameSummary {
                slug: variant.slug,
                title: variant.title,
                tagline: variant.tagline,
                iframe_src: iframe_src.clone(),
                login_required: variant.login_required,
                allowed_external_origins: allowed_external_origins.clone(),
            });
        }
    }

    games.sort_by(|left, right| left.slug.cmp(&right.slug));
    Ok(games)
}
