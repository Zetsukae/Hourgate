// Copyright TriAevum contributors
// SPDX-License-Identifier: GPL-3.0-or-later

//! Hourgate updates itself: the launcher and both games at once.
//!
//! Every release carries two small files beside its packages: [`DOCUMENT`]
//! names the version and, for each package, its size and SHA-256;
//! [`SIGNATURE`] is the publisher's signature over it
//! (`release_signature.rs`, the keys in `update-signing-keys.json`). Nothing
//! unsigned or not newer is ever offered, and the addresses are built here,
//! never read from the document.
//!
//! What was downloaded replaces the installation the way the player would do
//! it by hand:
//!
//! - Windows: the setup (or the portable file) runs over the same folder once
//!   this window is closed, then opens Hourgate again;
//! - Linux folder: the archive is unpacked beside the games and its files are
//!   moved over the old ones, then Hourgate starts again;
//! - Flatpak: its files belong to Flatpak, so only the page is offered.
//!
//! Saves, settings and prepared games are in no package, so they stay. Each
//! prepared game is then bound to its new package by the `refresh` job.

use std::io::Read;
use std::path::{Path, PathBuf};
use std::process::Command;
use std::time::Duration;

use forge_base::{CancelToken, ErrorKind, ForgeError, Operation, Result};
use forge_catalog::title::{title_of_package, HOURGATE_ID};
use forge_mods::{Downloader, HttpError, HttpRequest, HttpResponse};
use serde_json::Value;

use crate::layout::HostOs;
use crate::release_signature::{verify, Trust, MAX_SIGNATURE_BYTES};

pub const FORMAT: &str = "hourgate_update_v1";
pub const DOCUMENT: &str = "hourgate-update.json";
pub const SIGNATURE: &str = "hourgate-update-signature.json";
const RELEASES: &str = "https://github.com/Zetsukae/Hourgate/releases";
const USER_AGENT: &str = "Hourgate";
const MAX_DOCUMENT_BYTES: u64 = 64 * 1024;
/// Downloads and unpacked files wait here, beside both games.
const FOLDER: &str = "hourgate-update";
/// A folder to take the release from instead of GitHub, to try an update
/// before it is published. Its files need the same signature.
pub const TEST_FOLDER_VARIABLE: &str = "HOURGATE_UPDATE_FOLDER";
/// What the new Hourgate is started with.
pub const UPDATED_ARGUMENT: &str = "--self-updated";
/// What the old one is started with when the setup gave up.
pub const FAILED_ARGUMENT: &str = "--self-update-failed";

/// How this Hourgate came to the PC, which decides the file it needs.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Kind {
    WindowsSetup,
    WindowsPortable,
    LinuxFolder,
    /// Flatpak, or a folder that is no whole Hourgate: the player updates it.
    ByHand,
}

impl Kind {
    fn key(self) -> Option<&'static str> {
        match self {
            Self::WindowsSetup => Some("windows_setup"),
            Self::WindowsPortable => Some("windows_portable"),
            Self::LinuxFolder => Some("linux_folder"),
            Self::ByHand => None,
        }
    }

    fn file(self) -> Option<&'static str> {
        match self {
            Self::WindowsSetup => Some("Hourgate-Setup.exe"),
            Self::WindowsPortable => Some("Hourgate-Portable.exe"),
            Self::LinuxFolder => Some("Hourgate-Linux-x86_64.tar.xz"),
            Self::ByHand => None,
        }
    }
}

/// The folder that holds Hourgate and both games, and how it is updated.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Home {
    pub folder: PathBuf,
    pub kind: Kind,
}

/// The game packages directly in `folder`.
fn packages(folder: &Path) -> Vec<PathBuf> {
    let mut found: Vec<PathBuf> = std::fs::read_dir(folder)
        .into_iter()
        .flatten()
        .flatten()
        .map(|entry| entry.path())
        .filter(|path| title_of_package(path).is_some())
        .collect();
    found.sort();
    found
}

/// The home of the Hourgate whose program is in `program_folder`: that folder
/// itself, or the one above when it is started from inside a game's package.
pub fn home(program_folder: &Path, os: HostOs, env: &dyn Fn(&str) -> Option<String>) -> Home {
    let starter = if os == HostOs::Windows { "Hourgate.exe" } else { "Hourgate" };
    let folder = match program_folder.parent() {
        Some(parent) if title_of_package(program_folder).is_some() && parent.join(starter).is_file() => parent,
        _ => program_folder,
    };
    let whole = title_of_package(folder).is_none() && !packages(folder).is_empty() && folder.join(starter).is_file();
    let kind = match os {
        _ if !whole || env("FLATPAK_ID").as_deref() == Some(HOURGATE_ID) || env("APPIMAGE").is_some() => Kind::ByHand,
        HostOs::Windows if folder.join("unins000.exe").is_file() => Kind::WindowsSetup,
        HostOs::Windows => Kind::WindowsPortable,
        HostOs::Linux => Kind::LinuxFolder,
        _ => Kind::ByHand,
    };
    Home { folder: folder.to_path_buf(), kind }
}

/// The version that is here: the older one when an update was interrupted
/// between the two games. None for a folder without a released game.
pub fn installed_version(home: &Home) -> Option<String> {
    let version = |package: &PathBuf| {
        let manifest = [MANIFEST.to_string(), format!("docs/{MANIFEST}")]
            .iter()
            .find_map(|name| forge_base::fsutil::load_json_object(&package.join(name)).ok())?;
        manifest.get("release")?.get("version")?.as_str().map(str::to_string)
    };
    packages(&home.folder).iter().filter_map(version).min_by_key(|version| numbers(version))
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Package {
    pub bytes: u64,
    pub sha256: String,
    /// Its files once unpacked.
    pub unpacked_bytes: u64,
}

/// A newer release.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Release {
    pub version: String,
    /// The file for this Hourgate; None where the player updates by hand.
    pub package: Option<Package>,
}

/// The page of a release.
pub fn page(version: &str) -> String {
    format!("{RELEASES}/tag/v{version}")
}

/// `1.2.3` as numbers; anything else is no version of Hourgate.
fn numbers(version: &str) -> Option<[u32; 3]> {
    let mut parts = version.split('.').map(|part| {
        let plain = !part.is_empty() && part.len() <= 6 && part.bytes().all(|byte| byte.is_ascii_digit());
        plain.then(|| part.parse().ok()).flatten()
    });
    let found = [parts.next()??, parts.next()??, parts.next()??];
    parts.next().is_none().then_some(found)
}

fn invalid(message: &str) -> ForgeError {
    ForgeError::integrity(format!("The update information is not valid: {message}")).during(Operation::Update)
}

/// The release in a signed `document` when it is newer than `installed`.
pub fn newer(document: &[u8], signature: &[u8], trust: &Trust, installed: &str, kind: Kind) -> Result<Option<Release>> {
    verify(document, Some(signature), trust)?;
    let document: Value = serde_json::from_slice(document).map_err(|error| invalid(&error.to_string()))?;
    if document["format"] != FORMAT {
        return Err(invalid("unknown format"));
    }
    let version = document["version"].as_str().unwrap_or_default().to_string();
    let offered = numbers(&version).ok_or_else(|| invalid("no version"))?;
    // A version this program does not understand is a build of a developer.
    if numbers(installed).is_none_or(|installed| installed >= offered) {
        return Ok(None);
    }
    let package = match kind.key() {
        None => None,
        Some(key) => {
            let entry = &document["packages"][key];
            let bytes = entry["bytes"].as_u64().filter(|bytes| *bytes > 0).ok_or_else(|| invalid("no size"))?;
            let sha256 = entry["sha256"].as_str().filter(|text| forge_base::hashing::is_sha256_hex(text));
            let sha256 = sha256.ok_or_else(|| invalid("no checksum"))?.to_string();
            Some(Package { bytes, sha256, unpacked_bytes: entry["unpacked_bytes"].as_u64().unwrap_or(0) })
        }
    };
    Ok(Some(Release { version, package }))
}

/// Serves the files of a folder in the place of the release's.
struct FolderDownloader(PathBuf);

impl Downloader for FolderDownloader {
    fn open(&self, request: &HttpRequest<'_>) -> std::result::Result<HttpResponse, HttpError> {
        let name = request.url.rsplit('/').next().unwrap_or_default();
        let file = std::fs::File::open(self.0.join(name)).map_err(|error| HttpError::Transport(error.to_string()))?;
        Ok(HttpResponse { final_url: request.url.to_string(), body: Box::new(file) })
    }
}

/// GitHub, or the folder named by [`TEST_FOLDER_VARIABLE`].
pub fn source() -> Box<dyn Downloader> {
    match std::env::var_os(TEST_FOLDER_VARIABLE) {
        Some(folder) => Box::new(FolderDownloader(folder.into())),
        None => Box::new(forge_mods::UreqDownloader),
    }
}

/// A small file of the newest release; None when that release has none.
fn small_file(name: &str, limit: u64, downloader: &dyn Downloader) -> Result<Option<Vec<u8>>> {
    let url = format!("{RELEASES}/latest/download/{name}");
    let request =
        HttpRequest { url: &url, user_agent: USER_AGENT, timeout: Duration::from_secs(20), deadline: None };
    let failed = |message: String| ForgeError::new(ErrorKind::PreparationFailed, message).during(Operation::Update);
    let response = match downloader.open(&request) {
        Ok(response) => response,
        Err(HttpError::Status { code: 404, .. }) => return Ok(None),
        Err(error) => return Err(failed(error.to_string())),
    };
    if !response.final_url.starts_with("https://") {
        return Err(failed("the server redirected to an insecure address".to_string()));
    }
    let mut bytes = Vec::new();
    response.body.take(limit + 1).read_to_end(&mut bytes).map_err(|error| failed(error.to_string()))?;
    if bytes.len() as u64 > limit {
        return Err(invalid("too large"));
    }
    Ok(Some(bytes))
}

/// Looks for a release newer than `installed`.
pub fn look(installed: &str, kind: Kind, downloader: &dyn Downloader, trust: &Trust) -> Result<Option<Release>> {
    let Some(document) = small_file(DOCUMENT, MAX_DOCUMENT_BYTES, downloader)? else { return Ok(None) };
    let signature = small_file(SIGNATURE, MAX_SIGNATURE_BYTES, downloader)?.ok_or_else(|| invalid("not signed"))?;
    newer(&document, &signature, trust, installed, kind)
}

/// The room an update takes beside the games: the download, and for the
/// Linux folder also the unpacked files.
pub fn room_needed(kind: Kind, package: &Package) -> u64 {
    // A setup writes each new file beside the old one, one at a time.
    const SPARE: u64 = 1 << 30;
    package.bytes + SPARE + if kind == Kind::LinuxFolder { package.unpacked_bytes } else { 0 }
}

fn waiting_file(home: &Home) -> Result<PathBuf> {
    let name = home.kind.file().ok_or_else(|| ForgeError::internal("This Hourgate is updated by hand"))?;
    Ok(home.folder.join(FOLDER).join(name))
}

/// Downloads and checks the package of `release`.
pub fn fetch(
    home: &Home,
    release: &Release,
    downloader: &dyn Downloader,
    progress: &mut dyn FnMut(u64, u64),
    cancel: &CancelToken,
) -> Result<PathBuf> {
    let file = waiting_file(home)?;
    let package = release.package.as_ref().ok_or_else(|| ForgeError::internal("The release has no package"))?;
    let room = room_needed(home.kind, package);
    if forge_native::system::available_space(&home.folder).is_some_and(|free| free < room) {
        let gigabytes = room.div_ceil(1 << 30);
        let message = format!("{gigabytes} GB must be free in {}", home.folder.display());
        return Err(ForgeError::new(ErrorKind::StorageFull, message).during(Operation::Update));
    }
    let name = home.kind.file().expect("waiting_file checked it");
    let url = format!("{RELEASES}/download/v{}/{name}", release.version);
    let (bytes, sha256) = (package.bytes, package.sha256.as_str());
    forge_mods::download_large(&url, USER_AGENT, &file, bytes, sha256, downloader, progress, cancel)
        .map_err(|error| if error.kind == ErrorKind::Cancelled { error } else { error.during(Operation::Update) })?;
    Ok(file)
}

/// Refuses while a game or another Hourgate uses one of the packages.
pub fn check_idle(home: &Home, os: HostOs) -> Result<()> {
    for package in packages(&home.folder) {
        let activation = crate::layout::for_package(&package, &crate::layout::process_env, os)?.activation;
        if let Some(error) = crate::session::activity(&activation, os).busy_error(&activation, os, Operation::Update) {
            return Err(error);
        }
    }
    Ok(())
}

/// The command that updates a Windows installation once process `waits_for`
/// has ended (`release/hourgate.iss` reads `/SELFUPDATE`).
pub fn setup_command(home: &Home, file: &Path, waits_for: u32) -> Command {
    let mut command = Command::new(file);
    command
        .args(["/SILENT", "/SUPPRESSMSGBOXES", "/NORESTART", "/NOCANCEL"])
        .arg(format!("/SELFUPDATE={waits_for}"))
        .arg(format!("/DIR={}", home.folder.display()))
        .current_dir(std::env::temp_dir());
    command
}

fn io(message: String, error: std::io::Error) -> ForgeError {
    ForgeError::io(message, error).during(Operation::Update)
}

/// Unpacks the Linux archive beside the games and checks what is in it.
pub fn unpack(home: &Home, file: &Path, release: &Release) -> Result<PathBuf> {
    let staged = home.folder.join(FOLDER).join("new");
    if staged.exists() {
        std::fs::remove_dir_all(&staged).map_err(|error| io(format!("Cannot empty {}", staged.display()), error))?;
    }
    std::fs::create_dir_all(&staged).map_err(|error| io(format!("Cannot create {}", staged.display()), error))?;
    // The games' libraries are not for the system's own programs.
    let output = Command::new("tar")
        .env_remove("LD_LIBRARY_PATH")
        .arg("-xJf")
        .arg(file)
        .arg("--no-same-owner")
        .arg("-C")
        .arg(&staged)
        .output()
        .map_err(|error| io("Cannot start tar, which unpacks the update".to_string(), error))?;
    if !output.status.success() {
        let said = String::from_utf8_lossy(&output.stderr);
        let message = format!("tar could not unpack the update: {}", said.trim());
        return Err(ForgeError::new(ErrorKind::PreparationFailed, message).during(Operation::Update));
    }
    let unpacked = staged.join("Hourgate-Linux");
    check_unpacked(&home.folder, &unpacked, &release.version)?;
    Ok(unpacked)
}

const MANIFEST: &str = "release-manifest.json";

/// Every game that is here must be in the update, in its version.
fn check_unpacked(folder: &Path, unpacked: &Path, version: &str) -> Result<()> {
    let complete = unpacked.join("Hourgate").is_file()
        && packages(folder).iter().all(|package| {
            let Some(name) = package.file_name() else { return false };
            let new = unpacked.join(name);
            title_of_package(&new) == title_of_package(package)
                && forge_base::fsutil::load_json_object(&new.join(MANIFEST))
                    .is_ok_and(|manifest| manifest.get("release").is_some_and(|release| release["version"] == version))
        });
    if complete { Ok(()) } else { Err(invalid("the archive is not this version of Hourgate")) }
}

/// Moves the unpacked files over the old ones. The files that name the
/// version go last: until then an interrupted update is offered again.
pub fn move_over(folder: &Path, unpacked: &Path) -> Result<()> {
    let mut files = Vec::new();
    let mut folders = vec![unpacked.to_path_buf()];
    while let Some(current) = folders.pop() {
        let failed = |error| io(format!("Cannot read {}", current.display()), error);
        for entry in std::fs::read_dir(&current).map_err(failed)? {
            let entry = entry.map_err(failed)?;
            if entry.file_type().map_err(failed)?.is_dir() {
                folders.push(entry.path());
            } else {
                files.push(entry.path());
            }
        }
    }
    files.sort_by_key(|path| (path.file_name().is_some_and(|name| name == MANIFEST), path.clone()));
    for new in files {
        let old = folder.join(new.strip_prefix(unpacked).expect("found below it"));
        let failed = |error| io(format!("Cannot replace {}", old.display()), error);
        std::fs::create_dir_all(old.parent().expect("below the folder")).map_err(failed)?;
        std::fs::rename(&new, &old).map_err(failed)?;
    }
    Ok(())
}

/// Removes what an update left behind. A setup may still be closing, so a
/// file that is in use stays for the next start.
pub fn clean_up(home: &Home) {
    if home.kind == Kind::ByHand {
        return;
    }
    let folder = home.folder.join(FOLDER);
    for _ in 0..20 {
        if !folder.exists() || std::fs::remove_dir_all(&folder).is_ok() {
            return;
        }
        std::thread::sleep(Duration::from_millis(500));
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::release_signature::{generate_test_key, sign};
    use serde_json::json;

    fn no_env(_: &str) -> Option<String> {
        None
    }

    fn game(folder: &Path, name: &str, recipes: &str, version: &str) -> PathBuf {
        let package = folder.join(name);
        std::fs::create_dir_all(package.join("recipes")).unwrap();
        std::fs::write(package.join(recipes), b"{}").unwrap();
        std::fs::write(package.join(MANIFEST), json!({"release": {"version": version}}).to_string()).unwrap();
        package
    }

    fn both(folder: &Path, version: &str) {
        let [ocarina, majora] = forge_catalog::title::KNOWN;
        game(folder, "Hourwood", ocarina.packaged_recipes, version);
        game(folder, "Hourfall", majora.packaged_recipes, version);
        std::fs::write(folder.join("Hourgate"), version).unwrap();
        std::fs::write(folder.join("Hourgate.exe"), version).unwrap();
    }

    #[test]
    fn versions_are_compared_as_numbers() {
        assert!(numbers("1.0.10") > numbers("1.0.9"));
        assert!(numbers("1.10.0") > numbers("1.9.9"));
        for wrong in ["", "1.0", "1.0.0.0", "v1.0.0", "1.0.0-beta", "1..0", "1.0.99999999999", "1.0.+1"] {
            assert_eq!(numbers(wrong), None, "{wrong}");
        }
    }

    #[test]
    fn every_installation_knows_how_it_is_updated() {
        let directory = tempfile::tempdir().unwrap();
        let folder = directory.path();
        assert_eq!(home(folder, HostOs::Windows, &no_env).kind, Kind::ByHand, "no games here");
        both(folder, "1.0.1");
        let kind = |os| home(folder, os, &no_env).kind;
        assert_eq!((kind(HostOs::Windows), kind(HostOs::Linux)), (Kind::WindowsPortable, Kind::LinuxFolder));
        // Started from inside a game's package it is the same Hourgate.
        assert_eq!(home(&folder.join("Hourfall"), HostOs::Linux, &no_env), home(folder, HostOs::Linux, &no_env));
        std::fs::write(folder.join("unins000.exe"), b"").unwrap();
        assert_eq!(kind(HostOs::Windows), Kind::WindowsSetup);
        let flatpak = |name: &str| (name == "FLATPAK_ID").then(|| HOURGATE_ID.to_string());
        assert_eq!(home(folder, HostOs::Linux, &flatpak).kind, Kind::ByHand);
    }

    #[test]
    fn only_a_signed_newer_release_is_offered() {
        let (private, public) = generate_test_key();
        let trust = Trust { keys: vec![public], allow_unsigned: false };
        let document = json!({"format": FORMAT, "version": "1.0.2", "packages": {
            "windows_setup": {"bytes": 5, "sha256": "a".repeat(64), "unpacked_bytes": 9}}});
        let bytes = document.to_string().into_bytes();
        let signature = sign(&bytes, &private).unwrap().to_string().into_bytes();
        let offered = |installed: &str, kind| newer(&bytes, &signature, &trust, installed, kind);
        let release = offered("1.0.1", Kind::WindowsSetup).unwrap().unwrap();
        assert_eq!((release.version.as_str(), release.package.unwrap().bytes), ("1.0.2", 5));
        assert_eq!(offered("1.0.1", Kind::ByHand).unwrap().unwrap().package, None);
        for current in ["1.0.2", "1.0.3", "2.0.0", "0.5.0-alpha.1"] {
            assert_eq!(offered(current, Kind::WindowsSetup).unwrap(), None, "{current}");
        }
        assert!(offered("1.0.1", Kind::LinuxFolder).is_err(), "its file is missing");
        let changed = document.to_string().replace("1.0.2", "9.0.2").into_bytes();
        assert!(newer(&changed, &signature, &trust, "1.0.1", Kind::WindowsSetup).is_err());
        let stranger = Trust { keys: vec![generate_test_key().1], allow_unsigned: false };
        assert!(newer(&bytes, &signature, &stranger, "1.0.1", Kind::WindowsSetup).is_err());
    }

    #[test]
    fn a_release_is_found_and_only_its_right_file_is_kept() {
        let directory = tempfile::tempdir().unwrap();
        let (release_folder, folder) = (directory.path().join("release"), directory.path().join("home"));
        std::fs::create_dir_all(&release_folder).unwrap();
        both(&folder, "1.0.1");
        let home = home(&folder, HostOs::Windows, &no_env);
        let downloader = FolderDownloader(release_folder.clone());
        let (private, public) = generate_test_key();
        let trust = Trust { keys: vec![public], allow_unsigned: false };
        let content = b"the new setup";
        let document = json!({"format": FORMAT, "version": "1.0.2", "packages": {
            "windows_portable": {"bytes": content.len(), "sha256": forge_base::hashing::sha256_hex(content)}}});
        let bytes = document.to_string().into_bytes();
        std::fs::write(release_folder.join(DOCUMENT), &bytes).unwrap();
        assert!(look("1.0.1", home.kind, &downloader, &trust).is_err(), "unsigned");
        std::fs::write(release_folder.join(SIGNATURE), sign(&bytes, &private).unwrap().to_string()).unwrap();
        let release = look("1.0.1", home.kind, &downloader, &trust).unwrap().unwrap();

        std::fs::write(release_folder.join("Hourgate-Portable.exe"), b"something else").unwrap();
        let cancel = CancelToken::new();
        assert!(fetch(&home, &release, &downloader, &mut |_, _| {}, &cancel).is_err());
        assert_eq!(std::fs::read_dir(folder.join(FOLDER)).unwrap().count(), 0, "nothing wrong is kept");
        std::fs::write(release_folder.join("Hourgate-Portable.exe"), content).unwrap();
        let stopped = CancelToken::new();
        stopped.cancel();
        assert_eq!(fetch(&home, &release, &downloader, &mut |_, _| {}, &stopped).unwrap_err().kind, ErrorKind::Cancelled);
        assert_eq!(std::fs::read_dir(folder.join(FOLDER)).unwrap().count(), 0, "a stopped download leaves nothing");
        let file = fetch(&home, &release, &downloader, &mut |_, _| {}, &cancel).unwrap();
        assert_eq!(std::fs::read(&file).unwrap(), content);
        clean_up(&home);
        assert!(!folder.join(FOLDER).exists() && folder.join("Hourwood").exists());
    }

    #[test]
    fn new_files_replace_the_old_ones_and_the_players_stay() {
        let directory = tempfile::tempdir().unwrap();
        let (folder, unpacked) = (directory.path().join("home"), directory.path().join("new"));
        both(&folder, "1.0.1");
        both(&unpacked, "1.0.2");
        let save = folder.join("Hourwood/data/savedata/save0.bin");
        std::fs::create_dir_all(save.parent().unwrap()).unwrap();
        std::fs::write(&save, b"100 %").unwrap();
        std::fs::create_dir_all(unpacked.join("Hourwood/lib")).unwrap();
        std::fs::write(unpacked.join("Hourwood/lib/new.so"), b"").unwrap();
        check_unpacked(&folder, &unpacked, "1.0.2").unwrap();
        assert!(check_unpacked(&folder, &unpacked, "1.0.3").is_err());
        let home = Home { folder: folder.clone(), kind: Kind::LinuxFolder };
        assert_eq!(installed_version(&home).as_deref(), Some("1.0.1"));
        std::fs::write(folder.join("Hourfall").join(MANIFEST), r#"{"release": {"version": "1.0.2"}}"#).unwrap();
        assert_eq!(installed_version(&home).as_deref(), Some("1.0.1"), "one game is still behind");
        move_over(&folder, &unpacked).unwrap();
        assert_eq!(installed_version(&home).as_deref(), Some("1.0.2"));
        assert_eq!(std::fs::read(&save).unwrap(), b"100 %");
        assert_eq!(std::fs::read(folder.join("Hourgate")).unwrap(), b"1.0.2");
        assert!(folder.join("Hourwood/lib/new.so").exists());
        check_unpacked(&folder, &folder, "1.0.2").unwrap();
    }

    #[test]
    #[ignore = "reads two small files from GitHub"]
    fn the_real_releases_can_be_read() {
        let downloader = forge_mods::UreqDownloader;
        assert_eq!(small_file("no-such-file.json", 100, &downloader).unwrap(), None);
        let directory = tempfile::tempdir().unwrap();
        let file = directory.path().join("SHA256SUMS.txt");
        let url = format!("{RELEASES}/download/v1.0.1/SHA256SUMS.txt");
        let sums = small_file("../../download/v1.0.1/SHA256SUMS.txt", 1000, &downloader).unwrap().unwrap();
        let (bytes, sha256) = (sums.len() as u64, forge_base::hashing::sha256_hex(&sums));
        let mut seen = 0;
        let mut progress = |done, _| seen = done;
        forge_mods::download_large(&url, USER_AGENT, &file, bytes, &sha256, &downloader, &mut progress, &CancelToken::new())
            .unwrap();
        assert_eq!((std::fs::read(&file).unwrap(), seen), (sums, bytes));
    }

    /// Before a release: HOURGATE_UPDATE_FOLDER=its files, with --ignored.
    #[test]
    #[ignore = "reads the signed files of a release that is ready"]
    fn a_ready_release_is_trusted_by_this_hourgate() {
        assert!(std::env::var_os(TEST_FOLDER_VARIABLE).is_some(), "name the folder");
        let trust = Trust { keys: crate::release_signature::embedded_keys(), allow_unsigned: false };
        for kind in [Kind::WindowsSetup, Kind::WindowsPortable, Kind::LinuxFolder] {
            let release = look("1.0.1", kind, &*source(), &trust).unwrap().expect("a newer release");
            assert!(release.package.is_some());
        }
    }

    #[test]
    fn the_setup_gets_the_folder_and_whom_to_wait_for() {
        let home = Home { folder: PathBuf::from("C:/My Games/Hourgate"), kind: Kind::WindowsSetup };
        let command = setup_command(&home, Path::new("Hourgate-Setup.exe"), 42);
        let arguments: Vec<_> = command.get_args().map(|argument| argument.to_string_lossy().into_owned()).collect();
        assert!(arguments.contains(&"/SELFUPDATE=42".to_string()));
        assert!(arguments.contains(&"/DIR=C:/My Games/Hourgate".to_string()));
    }
}
