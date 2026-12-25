// Copyright TriAevum contributors
// SPDX-License-Identifier: GPL-3.0-or-later

//! `topscreen_assets.py`: Hourwood's own interface assets (the button sheet at
//! both sizes and the message letters), and the HD UI atlas from the user's
//! prepared HD UI texture pack when there is one.

use std::path::{Path, PathBuf};

use forge_base::fsutil::{atomic_write_bytes, atomic_write_json, load_json_object};
use forge_base::hashing::{hex, sha256_file};
use forge_base::{CancelToken, ForgeError, Result};
use serde_json::{json, Map, Value};

use crate::font_pack::{prepare_font_pack, ATTRIBUTION as FONT_ATTRIBUTION};
use crate::pyvalue::{identity_key, py_eq};
use crate::texture_pack::build_texture_pack;
use crate::Report;

/// 7: Hourwood draws the button sheet; the added Link animations are gone.
pub const IMPORT_VERSION: i64 = 7;
/// 5: Hourwood draws the message letters.
pub const FONT_IMPORT_VERSION: i64 = 5;
pub const TITLE: &str = "The Legend of Zelda: Ocarina of Time 3D";
pub const UI_ATLAS: &str = "custom_ui01.ctxb";
pub const LINK_ANIMATIONS: &str = "zelda_link_ext.zar";
pub const HD_FONT: &str = "ltn16.qbf";
/// The same drawing at four times its size, used without an HD UI pack.
pub const UI_ATLAS_SHARP: &str = "ui_atlas.png";
pub const UI_ATLAS_HD: &str = "ui_atlas_hd.png";
/// Package directory of the shipped assets.
pub const BUNDLED_DIRECTORY: [&str; 3] = ["resources", "topscreen", "hourwood"];
pub const UI_ATLAS_IDENTITY: (u64, &str) = (524_360, "5936746a308455ebddf46c6332536d304e458d438c1bd3e6029e6f1053c8a8af");
pub const UI_ATLAS_SHARP_IDENTITY: (u64, &str) =
    (299_011, "24e16ae6c1c19f9facc9fc20dfe5b839136da445ecd741ce27a70ad05c90af4f");
pub const HD_FONT_IDENTITY: (u64, &str) = (409_160, "6a6d7a523108f1732f4d8bfd02386d59372c93558993331e5e07a9939b64d216");

/// The package's verified interface assets.
#[derive(Clone, Debug)]
pub struct BundledAssets {
    pub ui_atlas: PathBuf,
    pub ui_atlas_sharp: PathBuf,
    pub hd_font: PathBuf,
}

fn sha256_hex_file(path: &Path, cancel: &CancelToken) -> Result<String> {
    Ok(hex(&sha256_file(path, cancel)?.1))
}

fn bundled(
    root: &Path,
    directory: [&str; 3],
    name: &str,
    expected: (u64, &str),
    cancel: &CancelToken,
) -> Result<PathBuf> {
    // `str(Path(...))`: the platform separator, as the Python message shows.
    let relative: PathBuf = directory.iter().copied().chain([name]).collect();
    let path = root.join(&relative);
    let valid = path.is_file()
        && std::fs::metadata(&path).is_ok_and(|metadata| metadata.len() == expected.0)
        && sha256_hex_file(&path, cancel)? == expected.1;
    if !valid {
        return Err(ForgeError::integrity(format!(
            "The Hourwood package is incomplete or modified: {}. Extract the release again.",
            relative.display()
        )));
    }
    Ok(path)
}

/// `bundled_assets`: the package's interface assets, verified.
pub fn bundled_assets(root: &Path, cancel: &CancelToken) -> Result<BundledAssets> {
    Ok(BundledAssets {
        ui_atlas: bundled(root, BUNDLED_DIRECTORY, UI_ATLAS, UI_ATLAS_IDENTITY, cancel)?,
        ui_atlas_sharp: bundled(root, BUNDLED_DIRECTORY, UI_ATLAS_SHARP, UI_ATLAS_SHARP_IDENTITY, cancel)?,
        hd_font: bundled(root, BUNDLED_DIRECTORY, HD_FONT, HD_FONT_IDENTITY, cancel)?,
    })
}

/// `checked_ui_atlas_hd`: a PNG with the native atlas's 2:1 aspect.
pub fn checked_ui_atlas_hd(path: &Path) -> Result<Vec<u8>> {
    let data = std::fs::read(path).map_err(|error| ForgeError::io(format!("Cannot read {}", path.display()), error))?;
    if data.get(..8) != Some(b"\x89PNG\r\n\x1a\n") || data.get(12..16) != Some(b"IHDR") {
        return Err(ForgeError::invalid(format!("The HD UI atlas is not a PNG: {}", path.display())));
    }
    let Some(size) = data.get(16..24) else {
        // Python's struct.error for a header cut inside IHDR.
        return Err(ForgeError::invalid(format!("The HD UI atlas is not a PNG: {}", path.display())));
    };
    let width = u32::from_be_bytes(size[..4].try_into().expect("four bytes"));
    let height = u32::from_be_bytes(size[4..].try_into().expect("four bytes"));
    if width < 512 || width % 512 != 0 || u64::from(width) != u64::from(height) * 2 {
        return Err(ForgeError::invalid(format!("The HD UI atlas has unexpected dimensions {width}x{height}")));
    }
    Ok(data)
}

/// The imported HD UI atlas beside a prepared texture pack.
pub fn topscreen_ui_atlas_hd(pack: Option<&Path>) -> Option<PathBuf> {
    beside(pack, UI_ATLAS_HD)
}

/// The added Link animations beside a texture pack: only a player's own file,
/// Hourwood has none.
pub fn topscreen_link_animations(pack: Option<&Path>) -> Option<PathBuf> {
    beside(pack, LINK_ANIMATIONS)
}

fn beside(pack: Option<&Path>, name: &str) -> Option<PathBuf> {
    let candidate = pack?.parent()?.join(name);
    candidate.is_file().then_some(candidate)
}

fn recipe_romfs_sha256(recipe: &Value) -> Result<&Value> {
    recipe
        .get("inputs")
        .and_then(|inputs| inputs.get("romfs"))
        .and_then(|romfs| romfs.get("sha256"))
        .ok_or_else(|| ForgeError::invalid("The recipe has no RomFS identity"))
}

fn receipt_matches(path: &Path, identity: &Value, pack: &Path, cancel: &CancelToken) -> Result<bool> {
    let receipt = load_json_object(path)?;
    if !receipt.get("source").is_some_and(|source| py_eq(source, identity)) {
        return Ok(false);
    }
    let digest = sha256_hex_file(pack, cancel)?;
    Ok(receipt.get("pack_sha256").and_then(Value::as_str) == Some(digest.as_str()))
}

/// `prepare_topscreen_assets`: the interface texture overrides with the HD
/// font coverage and the sharp button sheet beside them: the one of the
/// prepared HD UI texture pack, or Hourwood's own. Other titles get `None`.
///
/// `romfs` is the retained RomFS image (the font pack reads the native fonts
/// from it). The RomFS identity is the recipe's, as in Python.
pub fn prepare_topscreen_assets(
    root: &Path,
    data_root: &Path,
    recipe: &Value,
    romfs: &Path,
    ui_atlas_hd: Option<&Path>,
    report: Report<'_>,
    cancel: &CancelToken,
) -> Result<Option<PathBuf>> {
    if recipe.get("title").and_then(Value::as_str) != Some(TITLE) {
        return Ok(None);
    }
    let assets = bundled_assets(root, cancel)?;
    let sharp = ui_atlas_hd.unwrap_or(&assets.ui_atlas_sharp);
    let hd_atlas_sha256 = sha256_hex_file(sharp, cancel)?;
    let romfs_sha256 = recipe_romfs_sha256(recipe)?.clone();
    let mut identity = Map::new();
    identity.insert("import_version".into(), json!(IMPORT_VERSION));
    identity.insert("ui_atlas_sha256".into(), json!(UI_ATLAS_IDENTITY.1));
    identity.insert("ui_atlas_hd_sha256".into(), json!(hd_atlas_sha256));
    identity.insert("romfs_sha256".into(), romfs_sha256.clone());
    let directory = data_root.join("mods").join("topscreen").join(identity_key(&identity)?);
    let identity = Value::Object(identity);
    let pack = directory.join("atlas_overrides.o3tu");
    let atlas_hd = directory.join(UI_ATLAS_HD);
    let font_pack = directory.join("font_coverage.zip");
    let font_receipt_path = directory.join("fonts_import.json");
    let receipt_path = directory.join("import.json");

    let textures_valid = pack.is_file()
        && receipt_path.is_file()
        && receipt_matches(&receipt_path, &identity, &pack, cancel)?
        && atlas_hd.is_file()
        && sha256_hex_file(&atlas_hd, cancel)? == hd_atlas_sha256;
    let font_identity = json!({
        "font_import_version": FONT_IMPORT_VERSION,
        "font_sha256": HD_FONT_IDENTITY.1,
        "romfs_sha256": romfs_sha256,
    });
    let fonts_valid = font_pack.is_file()
        && font_receipt_path.is_file()
        && receipt_matches(&font_receipt_path, &font_identity, &font_pack, cancel)?;
    if textures_valid && fonts_valid {
        return Ok(Some(pack));
    }

    std::fs::create_dir_all(&directory)
        .map_err(|error| ForgeError::io(format!("Cannot create {}", directory.display()), error))?;
    if !textures_valid {
        report("topscreen", "Installing the interface's pictures...");
        let atlas = std::fs::read(&assets.ui_atlas)
            .map_err(|error| ForgeError::io(format!("Cannot read {}", assets.ui_atlas.display()), error))?;
        atomic_write_bytes(&pack, &build_texture_pack(&atlas)?)?;
        let mut receipt = Map::new();
        receipt.insert("source".into(), identity.clone());
        receipt.insert("pack_sha256".into(), json!(sha256_hex_file(&pack, cancel)?));
        receipt.insert("attribution".into(), json!("Hourwood; the places follow TopScreen / Single Screen Experience by M-1"));
        atomic_write_bytes(&atlas_hd, &checked_ui_atlas_hd(sharp)?)?;
        if ui_atlas_hd.is_some() {
            report("topscreen", "Installing the HD UI atlas from the HD UI texture pack...");
            receipt.insert("ui_atlas_hd_attribution".into(), json!("chubbycubby, OoT3D Vanilla UI/HUD"));
        }
        atomic_write_json(&receipt_path, &Value::Object(receipt))?;
    }
    if !fonts_valid {
        report("topscreen", "Preparing the message letters...");
        let manifest = prepare_font_pack(&assets.hd_font, romfs, &font_pack)?;
        let font_count = manifest.get("fonts").and_then(Value::as_array).map_or(0, Vec::len);
        atomic_write_json(
            &font_receipt_path,
            &json!({
                "source": font_identity,
                "pack_sha256": sha256_hex_file(&font_pack, cancel)?,
                "runtime_enabled": true,
                "minimum_output_height": 480,
                "status": "native_atlas_coverage_ready",
                "font_count": font_count,
                "attribution": FONT_ATTRIBUTION,
            }),
        )?;
    }
    Ok(Some(pack))
}

#[cfg(test)]
mod tests {
    use super::*;

    fn png_header(width: u32, height: u32) -> Vec<u8> {
        let mut data = b"\x89PNG\r\n\x1a\n".to_vec();
        data.extend(13u32.to_be_bytes());
        data.extend(b"IHDR");
        data.extend(width.to_be_bytes());
        data.extend(height.to_be_bytes());
        data.extend([8, 6, 0, 0, 0]);
        data.extend(b"fixture");
        data
    }

    #[test]
    fn hd_ui_atlas_must_be_a_two_to_one_png() {
        let directory = tempfile::tempdir().unwrap();
        for (name, atlas) in [
            ("square", png_header(2048, 2048)),
            ("odd", png_header(4000, 2000)),
            ("text", b"not a png at all, padded to the IHDR length".to_vec()),
        ] {
            let path = directory.path().join(format!("{name}.png"));
            std::fs::write(&path, atlas).unwrap();
            assert!(checked_ui_atlas_hd(&path).is_err(), "{name}");
        }
        let path = directory.path().join("native.png");
        std::fs::write(&path, png_header(512, 256)).unwrap();
        assert_eq!(checked_ui_atlas_hd(&path).unwrap(), png_header(512, 256));
    }

    #[test]
    fn other_title_does_not_install_oot3d_assets() {
        let directory = tempfile::tempdir().unwrap();
        let data = directory.path().join("data");
        let result = prepare_topscreen_assets(
            directory.path(),
            &data,
            &json!({"title": "Another title"}),
            &directory.path().join("other.bin"),
            None,
            &mut |_, _| {},
            &CancelToken::new(),
        )
        .unwrap();
        assert!(result.is_none());
        assert!(!data.exists());
    }

    #[test]
    fn missing_shipped_asset_is_a_package_error() {
        let directory = tempfile::tempdir().unwrap();
        let error = bundled_assets(directory.path(), &CancelToken::new()).unwrap_err();
        assert!(error.message.contains("package is incomplete or modified"));
        assert!(error.message.contains(UI_ATLAS));
    }
}
