// Copyright TriAevum contributors
// SPDX-License-Identifier: GPL-3.0-or-later

//! The two games in one launcher. Each game is a package of its own, with its
//! own program and data. The launcher stands in one of them or in the folder
//! above them; it finds both, and Home lets the player choose.

use std::path::{Path, PathBuf};

use forge_catalog::title::{self, ForgeTitle, KNOWN};

/// In the launcher's folder: the id of the game chosen last.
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
    let last = std::fs::read_to_string(folder.join(LAST_GAME)).unwrap_or_default();
    let mut found = packages_in(folder);
    let index = found.iter().position(|(title, _)| title.id == last.trim()).unwrap_or(0);
    if found.is_empty() { folder.to_path_buf() } else { found.swap_remove(index).1 }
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
        let _ = std::fs::write(folder.join(LAST_GAME), title.id);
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
    fn the_games_have_their_names() {
        let names: Vec<_> = KNOWN.iter().map(short_name).collect();
        assert_eq!(names, ["Ocarina of Time 3D", "Majora's Mask 3D"]);
    }
}
