// Copyright TriAevum contributors
// SPDX-License-Identifier: GPL-3.0-or-later

//! The product title Forge works on. One Forge serves both games: each game is
//! a package of its own with its own supported revisions, package identity and
//! data, and the package says which title it is ([`select_for_package`]). At any
//! moment one title is active; the other is neither recognized nor prepared,
//! and a dump of it is rejected with a diagnostic that names it.
//! `--features title-mm3d` only changes the title of a Forge without a package.
//!
//! Title facts here are identities only (the EUR code.bin digests the
//! titles' recipes pin), used to name a foreign dump; recipes stay the data.

use std::path::Path;
use std::sync::atomic::{AtomicUsize, Ordering};

/// Hourgate is one program for both games, so both packages have its app id.
pub const HOURGATE_ID: &str = "com.zetsukae.Hourgate";

/// One product title's Forge identity.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct ForgeTitle {
    /// Recipe `game` / title module id.
    pub id: &'static str,
    pub display_name: &'static str,
    /// The packaged supported revisions beside the installed Forge.
    pub packaged_recipes: &'static str,
    /// The source-tree supported revisions (developer fallback).
    pub embedded_recipes: &'static str,
    /// Per-user data folder name where a package cannot hold its data
    /// (AppImage/Flatpak); Windows keeps data in the package.
    pub data_namespace: &'static str,
    /// Product identity of the package (Flatpak id).
    pub package_identity: &'static str,
    /// The game's product name.
    pub forge_product: &'static str,
    /// The installed game executables take that name (`windows_executable` and
    /// `linux_executable` of `titles/<title>/product.json`). The package keeps
    /// the build output `TriAevum`; Forge's install step renames it.
    pub windows_executable: &'static str,
    pub linux_executable: &'static str,
    /// Lower-case code.bin SHA-256 of the title's known revisions.
    pub code_sha256: &'static [&'static str],
    /// Whether the title's runtime adapter has the offline interior-sun
    /// prebuild (`--prebuild-interior-sun`, OoT3D's titles/oot3d/environment).
    /// A title without one installs with no interior-sun step.
    pub offline_interior_sun: bool,
    /// Whether the title's installed launch profile selects the TopScreen UI
    /// profile (`--ui-profile topscreen` + `--topscreen-config`), OoT3D's
    /// per-game mod (TopScreen/SingleScreen). A title without it launches with
    /// the runtime's title UI (MM3D: dekui is integrated in the product code)
    /// and its profile carries no TopScreen option.
    pub topscreen_ui: bool,
    /// Names the title's renderer pipeline cache files in the renderer cache
    /// directory (`pipeline_cache_namespace` of `titles/<title>/product.json`;
    /// the runtime's title session uses the same value). The device pipeline
    /// preparation writes the file the title's runtime reads:
    /// `nri_pipeline_cache.<namespace>.bin`, or the original
    /// `nri_pipeline_cache.bin` for the empty namespace (OoT3D).
    pub pipeline_cache_namespace: &'static str,
    /// The desktop launch profile's `--input-admission` policy
    /// (`desktop_input_admission` of `titles/<title>/product.json`); empty adds
    /// no option (the runtime default, admission on).
    pub desktop_input_admission: &'static str,
}

pub const OOT3D: ForgeTitle = ForgeTitle {
    id: "oot3d",
    display_name: "The Legend of Zelda: Ocarina of Time 3D",
    packaged_recipes: "recipes/oot3d.json",
    embedded_recipes: "tools/triaevum_release/supported_revisions.json",
    data_namespace: "TriAevum",
    package_identity: HOURGATE_ID,
    forge_product: "Hourwood",
    windows_executable: "Hourwood.exe",
    linux_executable: "Hourwood",
    // EUR (tools/triaevum_release/supported_revisions.json).
    code_sha256: &["16a6b0aa4c4784680220a6f780f7f8a73cfb205557aa9f9f0e705179e0613220"],
    offline_interior_sun: true,
    topscreen_ui: true,
    pipeline_cache_namespace: "",
    // Parity with MC: EoT user_b at 4K on the Linux box 48.9 -> 68.3 fps, Kokiri
    // 83.9 -> 88.9 (PERF/LINUX_r7.md rounds 18-19). Input latency to be signed off.
    desktop_input_admission: "auto",
};

pub const MM3D: ForgeTitle = ForgeTitle {
    id: "mm3d",
    display_name: "The Legend of Zelda: Majora's Mask 3D",
    packaged_recipes: "recipes/mm3d.json",
    embedded_recipes: "titles/mm3d/forge/supported_revisions.json",
    data_namespace: "TriAevum-MM3D",
    package_identity: HOURGATE_ID,
    forge_product: "Hourfall",
    windows_executable: "Hourfall.exe",
    linux_executable: "Hourfall",
    // EUR CTR-P-AJRP code.bin (== USA v1.1), titles/mm3d/forge recipe.
    code_sha256: &["6eec27b1827eab2c87744ac38066d569ffe6fe75790b1eb3300bd91f5099038d"],
    // MM3D has no interior-sun prebuild (its scene inventory is not OoT3D's;
    // the runtime reads no interior-sun cache for MM3D).
    offline_interior_sun: false,
    // MM3D's per-game mod is dekui (in the product code); the runtime refuses
    // the TopScreen profile for any adapter but OoT3D EUR
    // (oot3d_native_a32_window_setup.cpp "TopScreen UI profile belongs to OoT3D EUR").
    topscreen_ui: false,
    // titles/mm3d/shaders/mm3d_shader_preparation.h (the session's namespace).
    pipeline_cache_namespace: "mm3d",
    // MC's 30 Hz update frame does not fit one 90 Hz period with admission on
    // (North/East Clock Town 80/73 fps on the Linux box); auto holds 90.
    desktop_input_admission: "auto",
};

/// Every title this source tree knows (for naming a foreign dump only).
pub const KNOWN: [ForgeTitle; 2] = [OOT3D, MM3D];

/// The active title's place in [`KNOWN`].
static ACTIVE: AtomicUsize = AtomicUsize::new(if cfg!(feature = "title-mm3d") { 1 } else { 0 });

/// The title Forge works on.
pub fn active() -> ForgeTitle {
    KNOWN[ACTIVE.load(Ordering::Acquire)]
}

/// Makes `title` the active one. Only while no task runs: a task reads the
/// title more than once.
pub fn select(title: &ForgeTitle) {
    if let Some(index) = KNOWN.iter().position(|known| known.id == title.id) {
        ACTIVE.store(index, Ordering::Release);
    }
}

/// The title of the package in `root`: the one whose recipes it brings.
pub fn title_of_package(root: &Path) -> Option<ForgeTitle> {
    KNOWN.into_iter().find(|title| root.join(title.packaged_recipes).is_file())
}

/// Makes the title of the package in `root` the active one; a folder that is
/// no package changes nothing.
pub fn select_for_package(root: &Path) -> ForgeTitle {
    if let Some(title) = title_of_package(root) {
        select(&title);
    }
    active()
}

impl ForgeTitle {
    fn knows_code(&self, code_sha256: &str) -> bool {
        let digest = code_sha256.to_ascii_lowercase();
        self.code_sha256.iter().any(|known| *known == digest)
    }
}

/// The other known title whose code.bin this is, if any (never `active`).
pub fn foreign_title(active: &ForgeTitle, code_sha256: &str) -> Option<ForgeTitle> {
    KNOWN.into_iter().find(|title| title.id != active.id && title.knows_code(code_sha256))
}

/// The diagnostic for a dump of another title.
pub fn foreign_title_message(active: &ForgeTitle, foreign: &ForgeTitle) -> String {
    format!(
        "this is a dump of {} ({}); {} plays only {} ({}). Choose {} for {}.",
        foreign.display_name, foreign.id, active.forge_product, active.display_name, active.id, foreign.forge_product, foreign.display_name
    )
}

/// Whether a runtime whose product information lists `titles` (its
/// `titles` array: the adapters the build contains) can run `active`. A
/// runtime that predates the field carries only OoT3D.
pub fn runtime_title_error(active: &ForgeTitle, titles: Option<&serde_json::Value>) -> Option<String> {
    let carries = match titles {
        None => active.id == OOT3D.id,
        Some(serde_json::Value::Array(items)) => items.iter().any(|item| item.as_str() == Some(active.id)),
        Some(_) => return Some("Runtime product information lists its titles incorrectly".to_owned()),
    };
    (!carries).then(|| {
        format!(
            "This Hourwood runtime does not contain {} ({}); {} needs a runtime built with that title.",
            active.display_name, active.id, active.forge_product
        )
    })
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn runtime_must_carry_the_forge_title() {
        use serde_json::json;
        let both = json!(["oot3d", "mm3d"]);
        let oot_only = json!(["oot3d"]);
        assert_eq!(runtime_title_error(&OOT3D, Some(&both)), None);
        assert_eq!(runtime_title_error(&MM3D, Some(&both)), None);
        assert_eq!(runtime_title_error(&OOT3D, Some(&oot_only)), None);
        // An older runtime (no field) is the OoT3D runtime, unchanged.
        assert_eq!(runtime_title_error(&OOT3D, None), None);
        // Negatives: the MM3D Forge refuses a runtime without MM3D, naming it.
        let refusal = runtime_title_error(&MM3D, Some(&oot_only)).unwrap();
        assert!(refusal.contains("Majora's Mask 3D") && refusal.contains("(mm3d)"), "{refusal}");
        assert!(runtime_title_error(&MM3D, None).is_some());
        assert!(runtime_title_error(&OOT3D, Some(&json!(["mm3d"]))).is_some());
        assert!(runtime_title_error(&OOT3D, Some(&json!("oot3d"))).is_some());
    }

    #[test]
    fn titles_are_isolated() {
        assert_ne!(OOT3D.packaged_recipes, MM3D.packaged_recipes);
        assert_ne!(OOT3D.embedded_recipes, MM3D.embedded_recipes);
        assert_ne!(OOT3D.data_namespace, MM3D.data_namespace);
        assert_eq!(OOT3D.package_identity, MM3D.package_identity);
        let mm = MM3D.code_sha256[0];
        let oot = OOT3D.code_sha256[0];
        assert_eq!(foreign_title(&OOT3D, mm), Some(MM3D));
        assert_eq!(foreign_title(&MM3D, &oot.to_ascii_uppercase()), Some(OOT3D));
        // Negative: the own title is never foreign; an unknown dump or a
        // digest prefix names no title.
        assert_eq!(foreign_title(&MM3D, mm), None);
        assert_eq!(foreign_title(&OOT3D, &"ab".repeat(32)), None);
        assert_eq!(foreign_title(&MM3D, &oot[..16]), None);
        let message = foreign_title_message(&OOT3D, &MM3D);
        assert!(message.contains("Majora's Mask 3D") && message.contains("(mm3d)"));
    }

    #[test]
    fn oot3d_forge_paths_are_unchanged() {
        assert_eq!(OOT3D.packaged_recipes, "recipes/oot3d.json");
        assert_eq!(OOT3D.embedded_recipes, "tools/triaevum_release/supported_revisions.json");
        assert_eq!(OOT3D.data_namespace, "TriAevum");
        assert_eq!(OOT3D.package_identity, HOURGATE_ID);
    }

    /// One title fact, three readers: `titles/<title>/product.json`, the
    /// runtime's title session (titles/mm3d/shaders/mm3d_shader_preparation.h,
    /// bound to the same file by mm3d_builtin_shader_packs_tests.cpp) and this
    /// table. OoT3D keeps the original cache file names.
    #[test]
    fn pipeline_cache_namespace_is_the_title_product_fact() {
        for (title, facts) in [
            (OOT3D, include_str!("../../../../../titles/oot3d/product.json")),
            (MM3D, include_str!("../../../../../titles/mm3d/product.json")),
        ] {
            let facts: serde_json::Value = serde_json::from_str(facts).unwrap();
            assert_eq!(facts["title"], title.id);
            assert_eq!(facts["pipeline_cache_namespace"], title.pipeline_cache_namespace);
        }
        assert_eq!(OOT3D.pipeline_cache_namespace, "");
        for (title, facts) in [
            (OOT3D, include_str!("../../../../../titles/oot3d/product.json")),
            (MM3D, include_str!("../../../../../titles/mm3d/product.json")),
        ] {
            let facts: serde_json::Value = serde_json::from_str(facts).unwrap();
            assert_eq!(facts["desktop_input_admission"].as_str().unwrap_or(""), title.desktop_input_admission);
        }
        assert_eq!(OOT3D.desktop_input_admission, "auto");
        assert_eq!(MM3D.desktop_input_admission, "auto");
        assert_eq!(MM3D.pipeline_cache_namespace, "mm3d");
    }

    #[test]
    fn a_package_names_its_title() {
        let folder = std::env::temp_dir().join(format!("forge-title-{}", std::process::id()));
        std::fs::create_dir_all(folder.join("recipes")).unwrap();
        assert_eq!(title_of_package(&folder), None);
        std::fs::write(folder.join(MM3D.packaged_recipes), b"{}").unwrap();
        assert_eq!(title_of_package(&folder), Some(MM3D));
        std::fs::remove_dir_all(&folder).unwrap();
    }
}
