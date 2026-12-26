// Copyright TriAevum contributors
// SPDX-License-Identifier: GPL-3.0-or-later

//! The two games as one launcher. Each game has a package of its own, with its
//! own program, data and launcher; two packages in the same folder find each
//! other, and Home shows both games. Choosing the other one opens its launcher
//! in this window's place.

use std::path::{Path, PathBuf};

use eframe::egui::Pos2;
use forge_catalog::title::{ForgeTitle, ACTIVE, KNOWN};

/// `--at X,Y`: where the window opens, in logical points.
pub const AT: &str = "--at";

/// The game's name on its button.
pub fn short_name(title: &ForgeTitle) -> &'static str {
    let name = title.display_name;
    name.rsplit_once(": ").map_or(name, |(_, short)| short)
}

/// The launcher of the other game, when its package is beside `root`.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Neighbour {
    pub title: ForgeTitle,
    pub launcher: PathBuf,
}

pub fn neighbour(root: &Path) -> Option<Neighbour> {
    let other = KNOWN.into_iter().find(|title| title.id != ACTIVE.id)?;
    let launcher = std::env::current_exe().ok()?.file_name()?.to_owned();
    let mut found: Vec<PathBuf> = std::fs::read_dir(root.parent()?)
        .ok()?
        .flatten()
        .map(|entry| entry.path())
        .filter(|folder| folder != root && folder.join(other.packaged_recipes).is_file())
        .map(|folder| folder.join(&launcher))
        .filter(|launcher| launcher.is_file())
        .collect();
    // Always the same one of several.
    found.sort();
    found.into_iter().next().map(|launcher| Neighbour { title: other, launcher })
}

/// Opens the other launcher where this window is.
pub fn open(neighbour: &Neighbour, at: Option<Pos2>) -> std::io::Result<()> {
    let mut command = std::process::Command::new(&neighbour.launcher);
    command.current_dir(neighbour.launcher.parent().unwrap_or(Path::new(".")));
    if let Some(at) = at {
        command.args([AT, &format!("{},{}", at.x.round(), at.y.round())]);
    }
    command.spawn().map(drop)
}

/// The place an `--at` argument names.
pub fn parse_place(text: &str) -> Option<Pos2> {
    let (x, y) = text.split_once(',')?;
    let place = Pos2::new(x.trim().parse().ok()?, y.trim().parse().ok()?);
    place.is_finite().then_some(place)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn the_other_package_beside_this_one_is_found() {
        let directory = tempfile::tempdir().unwrap();
        let folder = |name: &str| {
            let folder = directory.path().join(name);
            std::fs::create_dir_all(folder.join("recipes")).unwrap();
            folder
        };
        let (own, other) = (folder("own"), folder("other"));
        std::fs::write(own.join(ACTIVE.packaged_recipes), b"{}").unwrap();
        assert_eq!(neighbour(&own), None);
        let title = KNOWN.into_iter().find(|title| title.id != ACTIVE.id).unwrap();
        std::fs::write(other.join(title.packaged_recipes), b"{}").unwrap();
        // A package without its launcher is not offered.
        assert_eq!(neighbour(&own), None);
        let launcher = other.join(std::env::current_exe().unwrap().file_name().unwrap());
        std::fs::write(&launcher, b"").unwrap();
        assert_eq!(neighbour(&own), Some(Neighbour { title, launcher }));
    }

    #[test]
    fn names_and_places() {
        let names: Vec<_> = KNOWN.iter().map(short_name).collect();
        assert_eq!(names, ["Ocarina of Time 3D", "Majora's Mask 3D"]);
        assert_eq!(parse_place("12,-40"), Some(Pos2::new(12.0, -40.0)));
        assert_eq!((parse_place("12"), parse_place("a,b"), parse_place("NaN,1")), (None, None, None));
    }
}
