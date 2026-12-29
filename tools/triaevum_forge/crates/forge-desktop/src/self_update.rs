// Copyright TriAevum contributors
// SPDX-License-Identifier: GPL-3.0-or-later

//! Hourgate updates itself (`forge_core::self_update`): it looks for a new
//! release when it opens, Home offers it, and one press downloads and
//! installs it and opens the new Hourgate, which then brings both prepared
//! games up to date one after the other (the `refresh` job, without the ROM).

use std::path::PathBuf;
use std::sync::atomic::{AtomicBool, Ordering};
use std::sync::{Arc, Mutex, OnceLock};

use eframe::egui::{self, Button, Label, RichText, Vec2};
use forge_base::{CancelToken, ErrorKind, ForgeError};
use forge_core::layout::{process_env, HostOs};
use forge_core::release_signature::Trust;
use forge_core::self_update::{self as engine, Home, Kind, Release};
use forge_core::state::InstallationState;

use crate::app::{Action, DialogKind, ForgeApp, Recorder};
use crate::install::{Event, Notifier};
use crate::texts::{Msg, Texts};

/// Beside the choice of the game (`games.rs`); there while looking is off.
const OFF: &str = "hourgate-no-update-check.txt";

/// Whether the last update brought this window (`main`): Some(false) when the
/// setup gave up.
static OPENED_BY_UPDATE: OnceLock<bool> = OnceLock::new();

pub fn opened_by_update(finished: bool) {
    let _ = OPENED_BY_UPDATE.set(finished);
}

/// Both games are brought up to date after the launcher was.
struct Finishing {
    /// The game that was open.
    first: PathBuf,
    /// Its update was started already.
    tried: bool,
    seen_both: bool,
    /// What the updates changed in the settings, for the last message.
    changes: Vec<String>,
}

#[derive(Default)]
pub struct SelfUpdateState {
    started: bool,
    home: Option<Home>,
    /// The newer release, once the look has found one.
    found: Arc<Mutex<Option<Release>>>,
    /// The download or installation runs.
    pub running: bool,
    /// The new Hourgate takes over: this window closes.
    leaving: Arc<AtomicBool>,
    finishing: Option<Finishing>,
}

impl SelfUpdateState {
    /// The layout probe's release.
    pub fn sample(&mut self) {
        let package = engine::Package { bytes: 745 << 20, sha256: String::new(), unpacked_bytes: 0 };
        *self.found.lock().unwrap() = Some(Release { version: "1.10.12".into(), package: Some(package) });
    }

    pub fn clear(&mut self) {
        *self.found.lock().unwrap() = None;
    }

    /// The games are following the updated launcher.
    pub fn finishing(&self) -> bool {
        self.finishing.is_some()
    }

    /// Keeps a finished game's message for the end; false when no update of
    /// the launcher is being finished.
    pub fn collect(&mut self, message: &str) -> bool {
        let Some(finishing) = &mut self.finishing else { return false };
        // The first paragraph only says that the game is up to date.
        if let Some((_, changes)) = message.split_once("\n\n") {
            finishing.changes.push(format!("{}: {changes}", crate::texts::title_name()));
        }
        true
    }
}

fn off_file(home: &Home) -> PathBuf {
    crate::games::choice_folder(&home.folder, &process_env).join(OFF)
}

/// Whether Hourgate looks for updates; None where it cannot.
pub fn looks(app: &ForgeApp) -> Option<bool> {
    app.self_update.home.as_ref().map(|home| !off_file(home).exists())
}

pub fn set_looks(app: &mut ForgeApp, on: bool, context: &egui::Context) {
    let Some(home) = app.self_update.home.clone() else { return };
    let file = off_file(&home);
    if on {
        let _ = std::fs::remove_file(file);
        look(app, home, context);
    } else {
        let _ = std::fs::write(file, b"");
        app.self_update.clear();
    }
}

/// Looks for a release on a thread nobody waits for. No connection, no
/// message: the next start looks again.
fn look(app: &ForgeApp, home: Home, context: &egui::Context) {
    let (found, context) = (Arc::clone(&app.self_update.found), context.clone());
    let wanted = !off_file(&home).exists();
    std::thread::spawn(move || {
        engine::clean_up(&home);
        let trust = Trust { keys: forge_core::release_signature::embedded_keys(), allow_unsigned: false };
        let Some(installed) = engine::installed_version(&home).filter(|_| wanted && !trust.keys.is_empty()) else {
            return;
        };
        if let Ok(Some(release)) = engine::look(&installed, home.kind, &*engine::source(), &trust) {
            *found.lock().unwrap() = Some(release);
            context.request_repaint();
        }
    });
}

fn start_up(app: &mut ForgeApp, context: &egui::Context) {
    app.self_update.started = true;
    let folder = std::env::current_exe().ok().and_then(|path| Some(path.parent()?.to_path_buf()));
    let Some(home) = folder.map(|folder| engine::home(&folder, HostOs::current(), &process_env)) else { return };
    if engine::installed_version(&home).is_none() {
        return;
    }
    app.self_update.home = Some(home.clone());
    look(app, home, context);
    match OPENED_BY_UPDATE.get() {
        Some(true) => {
            let first = app.installation.root.clone();
            app.self_update.finishing = Some(Finishing { first, tried: false, seen_both: false, changes: Vec::new() });
        }
        Some(false) => app.push_dialog(DialogKind::Error, failed_text(&app.texts, "")),
        None => {}
    }
}

/// Every frame: the first one's checks, the end of this window, and the
/// games that follow the launcher.
pub fn poll(app: &mut ForgeApp, context: &egui::Context) {
    if app.freeze_state {
        return;
    }
    if !app.self_update.started {
        start_up(app, context);
    }
    if app.self_update.leaving.swap(false, Ordering::SeqCst) {
        return app.close(context);
    }
    finish(app, context);
}

fn finish(app: &mut ForgeApp, context: &egui::Context) {
    if !app.idle() || app.game_running {
        return;
    }
    let Some(state) = &app.state else { return };
    let behind = matches!(state, InstallationState::UpdateAvailable { .. });
    let Some(finishing) = &mut app.self_update.finishing else { return };
    // A game that could not follow explains itself on Home, with Retry.
    if app.failure.is_some() || app.maintenance.question.is_some() {
        app.self_update.finishing = None;
        return;
    }
    if behind && !finishing.tried {
        finishing.tried = true;
        return crate::maintenance::follow_launcher(app);
    }
    let at_first = app.installation.root == finishing.first;
    if app.neighbour.is_some() && (!finishing.seen_both || !at_first) {
        finishing.seen_both = true;
        finishing.tried = false;
        let before = app.installation.root.clone();
        app.open_other_game(context);
        if app.installation.root == before {
            // It says why it did not open.
            app.self_update.finishing = None;
        }
        return;
    }
    let changes = app.self_update.finishing.take().map(|finishing| finishing.changes).unwrap_or_default();
    let mut message = app.t(Msg::SelfUpdateDone { version: &app.package_version });
    for change in changes {
        message.push_str("\n\n");
        message.push_str(&change);
    }
    app.push_dialog(DialogKind::Info, message);
}

/// Home's button.
pub fn begin(app: &mut ForgeApp) {
    let release = app.self_update.found.lock().unwrap().clone();
    let (Some(home), Some(release)) = (app.self_update.home.clone(), release) else { return };
    if !app.idle() || home.kind == Kind::ByHand {
        return;
    }
    app.self_update.running = true;
    let (texts, leaving) = (app.texts.clone(), Arc::clone(&app.self_update.leaving));
    let stage = download_text(&texts, 0, &release);
    app.start_task(stage, move |_, notify, cancel| match install(&home, &release, &texts, &notify, &cancel) {
        // The task goes on until the window is closed.
        Ok(()) => {
            leaving.store(true, Ordering::SeqCst);
            notify.send(Event::Stage(texts.get(Msg::SelfUpdateInstalling)));
        }
        Err(error) if error.kind == ErrorKind::Cancelled => notify.send(Event::SelfUpdateEnded(None)),
        Err(error) => notify.send(Event::SelfUpdateEnded(Some(error_text(&home, &release, &error, &texts)))),
    });
}

fn download_text(texts: &Texts, done: u64, release: &Release) -> String {
    let total = release.package.as_ref().map_or(0, |package| package.bytes);
    texts.get(Msg::SelfUpdateDownload { done: done >> 20, total: total.div_ceil(1 << 20) })
}

/// Downloads the release and hands over to it.
fn install(
    home: &Home,
    release: &Release,
    texts: &Texts,
    notify: &Notifier,
    cancel: &CancelToken,
) -> forge_base::Result<()> {
    engine::check_idle(home, HostOs::current())?;
    let mut progress = |done: u64, total: u64| {
        notify.send(Event::Stage(download_text(texts, done, release)));
        notify.send(Event::Progress { done, total: Some(total) });
    };
    let file = engine::fetch(home, release, &*engine::source(), &mut progress, cancel)?;
    notify.send(Event::Stage(texts.get(Msg::SelfUpdateInstalling)));
    let mut next = if home.kind == Kind::LinuxFolder {
        let unpacked = engine::unpack(home, &file, release)?;
        cancel.check()?;
        // A game may have been started during the download.
        engine::check_idle(home, HostOs::current())?;
        engine::move_over(&home.folder, &unpacked)?;
        let mut next = std::process::Command::new(home.folder.join("Hourgate"));
        next.arg(engine::UPDATED_ARGUMENT).current_dir(&home.folder);
        next
    } else {
        cancel.check()?;
        engine::check_idle(home, HostOs::current())?;
        engine::setup_command(home, &file, std::process::id())
    };
    next.spawn().map_err(|error| ForgeError::io(format!("Cannot start {}", file.display()), error))?;
    Ok(())
}

fn failed_text(texts: &Texts, error: &str) -> String {
    texts.get(Msg::SelfUpdateFailed { error }).trim_end().to_string()
}

fn error_text(home: &Home, release: &Release, error: &ForgeError, texts: &Texts) -> String {
    match (error.kind, &release.package) {
        (ErrorKind::StorageFull, Some(package)) => {
            let gigabytes = engine::room_needed(home.kind, package).div_ceil(1 << 30);
            texts.get(Msg::SelfUpdateNoRoom { gigabytes })
        }
        (ErrorKind::Busy, _) => {
            let explanation = forge_core::explain::explain(error);
            format!("{}\n\n{}", texts.title(&explanation), texts.next_action(&explanation))
        }
        _ => failed_text(texts, &error.message),
    }
}

/// Home's notice of a newer Hourgate, above the game's own card.
pub fn notice(app: &ForgeApp, ui: &mut egui::Ui, record: &mut Recorder, actions: &mut Vec<Action>) {
    let release = app.self_update.found.lock().unwrap().clone();
    let Some(release) = release.filter(|_| !app.busy) else { return };
    let heading = app.t(Msg::SelfUpdateHeading { version: &release.version });
    let heading = RichText::new(heading).size(19.0).family(crate::theme::bold()).color(crate::theme::ACCENT);
    record.add(ui, "self_update_heading", "label", Label::new(heading).wrap());
    let body = match &release.package {
        Some(package) => Msg::SelfUpdateBody { megabytes: package.bytes.div_ceil(1 << 20) },
        None => Msg::SelfUpdateByHand,
    };
    record.add(ui, "self_update_body", "label", Label::new(app.t(body)).wrap());
    ui.add_space(4.0);
    let page = engine::page(&release.version);
    ui.horizontal_wrapped(|ui| {
        if release.package.is_some() {
            let button = Button::new(RichText::new(app.t(Msg::ButtonSelfUpdate)).size(17.0)).min_size(Vec2::new(186.0, 36.0));
            if record.button(ui, app.idle() && !app.game_running, "self_update", button) {
                actions.push(Action::SelfUpdate);
            }
            ui.add_space(8.0);
            record.links(ui, [("self_update_news", &app.t(Msg::SelfUpdateNews), &page)]);
        } else {
            record.links(ui, [("self_update_news", &app.t(Msg::ButtonSelfUpdatePage), &page)]);
        }
    });
    ui.add_space(8.0);
    crate::theme::rule(ui);
}

/// About's switch.
pub fn switch(app: &ForgeApp, ui: &mut egui::Ui, record: &mut Recorder, actions: &mut Vec<Action>) {
    // The probe has no home; it shows the switch on.
    let Some(mut on) = looks(app).or(app.freeze_state.then_some(true)) else { return };
    ui.add_space(10.0);
    let response = ui.checkbox(&mut on, app.t(Msg::SelfUpdateCheckbox));
    record.push("self_update_check", "checkbox", &response);
    if response.changed() {
        actions.push(Action::LookForUpdates(on));
    }
    record.add(ui, "self_update_note", "label", Label::new(app.t(Msg::SelfUpdateCheckboxNote)).wrap());
}
