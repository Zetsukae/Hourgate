// Copyright TriAevum contributors
// SPDX-License-Identifier: GPL-3.0-or-later

//! The two games in one launcher. Each game is a package of its own, with its
//! own program and data. The launcher stands in one of them or in the folder
//! above them; it finds both, and Home lets the player choose.

use std::path::{Path, PathBuf};

use forge_catalog::title::{self, ForgeTitle, HOURGATE_ID, KNOWN};
use forge_core::layout::process_env;

/// The id of the game chosen last, in the launcher's folder or, in a Flatpak,
/// where that cannot be written, in the app's data folder.
const LAST_GAME: &str = "hourgate-game.txt";

/// The game's name on its button.
pub fn short_name(title: &ForgeTitle) -> &'static str {
    let name = title.display_name;
    name.rsplit_once(": ").map_or(name, |(_, short)| short)
}

/// The first package of each game directly in `folder`, by name.
fn packages_in(folder: &Path) -> Vec<(ForgeTitle, PathBuf)> {
    let mut folders: Vec<PathBuf> =
        std::fs::read_dir(folder).into_iter().flatten().flatten().map(|entry| entry.path()).collect();
    folders.sort();
    let find = |title: ForgeTitle| {
        folders.iter().find(|root| title::title_of_package(root) == Some(title)).map(|root| (title, root.clone()))
    };
    KNOWN.into_iter().filter_map(find).collect()
}

/// The package a launcher in `folder` opens: its own, else the game chosen
/// last of those below it. A folder without any is its own package, whose
/// missing files Home explains.
pub fn package_for(folder: &Path) -> PathBuf {
    if title::title_of_package(folder).is_some() {
        return folder.to_path_buf();
    }
    let last = std::fs::read_to_string(choice_folder(folder, &process_env).join(LAST_GAME)).unwrap_or_default();
    let mut found = packages_in(folder);
    let index = found.iter().position(|(title, _)| title.id == last.trim()).unwrap_or(0);
    if found.is_empty() { folder.to_path_buf() } else { found.swap_remove(index).1 }
}

/// Where the launcher keeps what belongs to no game.
pub fn choice_folder(folder: &Path, env: &dyn Fn(&str) -> Option<String>) -> PathBuf {
    let data = env("XDG_DATA_HOME").map(PathBuf::from).filter(|path| path.is_absolute());
    match data {
        Some(data) if env("FLATPAK_ID").as_deref() == Some(HOURGATE_ID) => data,
        _ => folder.to_path_buf(),
    }
}

/// Keeps the choice for the next start of a launcher above both packages.
pub fn remember(root: &Path) {
    let Some(folder) = std::env::current_exe().ok().and_then(|path| Some(path.parent()?.to_path_buf())) else { return };
    remember_in(&folder, root);
}

fn remember_in(folder: &Path, root: &Path) {
    if root.parent() != Some(folder) {
        return;
    }
    if let Some(title) = title::title_of_package(root) {
        // Only a convenience: a folder that cannot be written opens the first game.
        let _ = std::fs::write(choice_folder(folder, &process_env).join(LAST_GAME), title.id);
    }
}

/// The other game, when its package is beside `root`.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Neighbour {
    pub title: ForgeTitle,
    pub root: PathBuf,
}

pub fn neighbour(root: &Path) -> Option<Neighbour> {
    let own = title::title_of_package(root)?;
    let (title, root) = packages_in(root.parent()?).into_iter().find(|(title, _)| *title != own)?;
    Some(Neighbour { title, root })
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn both_packages_are_found_and_the_choice_is_kept() {
        let directory = tempfile::tempdir().unwrap();
        let home = directory.path();
        assert_eq!(package_for(home), home);
        let [ocarina, majora] = KNOWN;
        let package = |name: &str, title: ForgeTitle| {
            let folder = home.join(name);
            std::fs::create_dir_all(folder.join("recipes")).unwrap();
            std::fs::write(folder.join(title.packaged_recipes), b"{}").unwrap();
            folder
        };
        let first = package("Hourwood", ocarina);
        assert_eq!((package_for(home), neighbour(&first)), (first.clone(), None));
        let second = package("Hourfall", majora);
        assert_eq!(neighbour(&first), Some(Neighbour { title: majora, root: second.clone() }));
        assert_eq!(neighbour(&second), Some(Neighbour { title: ocarina, root: first.clone() }));
        // Ocarina first, until the other one was chosen.
        assert_eq!(package_for(home), first);
        remember_in(home, &second);
        assert_eq!(package_for(home), second);
        // A launcher inside a package opens that one and keeps nothing.
        remember_in(&first, &second);
        assert_eq!(package_for(&first), first);
        assert!(!first.join(LAST_GAME).exists());
    }

    #[test]
    fn a_flatpak_keeps_the_choice_in_its_data() {
        let data = if cfg!(windows) { r"C:\data" } else { "/data" };
        let env = |id: &'static str| move |name: &str| match name {
            "FLATPAK_ID" => Some(id.to_string()),
            "XDG_DATA_HOME" => Some(data.to_string()),
            _ => None,
        };
        let folder = Path::new("games");
        assert_eq!(choice_folder(folder, &env(HOURGATE_ID)), Path::new(data));
        assert_eq!(choice_folder(folder, &env("another.app")), folder);
        assert_eq!(choice_folder(folder, &|_| None), folder);
    }

    #[test]
    fn the_games_have_their_names() {
        let names: Vec<_> = KNOWN.iter().map(short_name).collect();
        assert_eq!(names, ["Ocarina of Time 3D", "Majora's Mask 3D"]);
    }
}
