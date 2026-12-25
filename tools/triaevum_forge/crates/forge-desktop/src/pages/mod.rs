// Copyright TriAevum contributors
// SPDX-License-Identifier: GPL-3.0-or-later

//! The window's pages and the navigation between them.

pub mod about;
pub mod data;
pub mod diagnostics;
pub mod enhancements;
pub mod home;

use eframe::egui::{self, Button, RichText};

use crate::app::{Action, ForgeApp, Recorder};
use crate::texts::{Msg, Texts};

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Page {
    Home,
    Enhancements,
    Data,
    Diagnostics,
    About,
}

impl Page {
    pub const ALL: [Page; 5] = [Self::Home, Self::Enhancements, Self::Data, Self::Diagnostics, Self::About];

    pub fn code(self) -> &'static str {
        match self {
            Self::Home => "home",
            Self::Enhancements => "enhancements",
            Self::Data => "data",
            Self::Diagnostics => "diagnostics",
            Self::About => "about",
        }
    }

    fn label(self) -> Msg<'static> {
        match self {
            Self::Home => Msg::NavHome,
            Self::Enhancements => Msg::NavEnhancements,
            Self::Data => Msg::NavData,
            Self::Diagnostics => Msg::NavDiagnostics,
            Self::About => Msg::NavAbout,
        }
    }

    fn widget(self) -> &'static str {
        match self {
            Self::Home => "nav_home",
            Self::Enhancements => "nav_enhancements",
            Self::Data => "nav_data",
            Self::Diagnostics => "nav_diagnostics",
            Self::About => "nav_about",
        }
    }
}

/// The parts of the pages that stay closed until someone asks for them.
pub const SECTIONS: [&str; 5] = ["hd_more", "mod_more", "experts", "data_files", "diagnostics_more"];

/// A line that opens and closes the section `name`; true while it is open.
pub fn expander(
    app: &ForgeApp,
    ui: &mut egui::Ui,
    record: &mut Recorder,
    actions: &mut Vec<Action>,
    name: &'static str,
    title: Msg,
) -> bool {
    debug_assert!(SECTIONS.contains(&name));
    let open = app.open_sections.contains(name);
    let arrow = if open { "\u{25be}" } else { "\u{25b8}" };
    if record.plain(ui, true, name, Button::new(format!("{arrow} {}", app.t(title))).frame(false)) {
        actions.push(Action::ToggleSection(name));
    }
    open
}

/// A button with what it does beside it, or below it on a narrow window;
/// true when it was pressed.
pub fn choice(
    ui: &mut egui::Ui,
    record: &mut Recorder,
    names: (&'static str, &'static str),
    (enabled, open): (bool, bool),
    button: Button,
    hint: String,
) -> bool {
    const WIDTH: f32 = 200.0;
    let button = button.min_size(egui::vec2(WIDTH, 32.0));
    let hint = egui::Label::new(RichText::new(hint).small()).wrap();
    let pressed = if ui.available_width() < 2.2 * WIDTH {
        // In a row of its own: its title stays in the middle.
        let pressed = ui.horizontal(|ui| record.choice(ui, enabled, names.0, open, button)).inner;
        record.add(ui, names.1, "label", hint);
        pressed
    } else {
        ui.horizontal(|ui| {
            let pressed = record.choice(ui, enabled, names.0, open, button);
            ui.add_space(6.0);
            record.add(ui, names.1, "label", hint);
            pressed
        })
        .inner
    };
    ui.add_space(4.0);
    pressed
}

/// The tabs; they wrap onto a second row on a narrow window.
pub fn navigation(ui: &mut egui::Ui, texts: &Texts, current: Page, record: &mut Recorder, actions: &mut Vec<Action>) {
    ui.horizontal_wrapped(|ui| {
        ui.spacing_mut().item_spacing.x = 4.0;
        for page in Page::ALL {
            let open = page == current;
            let text = RichText::new(texts.get(page.label())).size(17.0).family(crate::theme::bold()).color(egui::Color32::TRANSPARENT);
            // The scope below hides a tab's width from the wrapping row.
            let font = egui::FontId::new(17.0, crate::theme::bold());
            let title = ui.painter().layout_no_wrap(texts.get(page.label()), font, crate::theme::ON_COLOUR);
            if ui.cursor().left() > ui.max_rect().left() && ui.cursor().left() + title.size().x + 36.0 > ui.max_rect().right() {
                ui.end_row();
            }
            let button = Button::new(text).fill(egui::Color32::TRANSPARENT).stroke(egui::Stroke::NONE).min_size(egui::vec2(0.0, 34.0)).wrap_mode(egui::TextWrapMode::Extend);
            let response = ui.scope(|ui| {
                ui.spacing_mut().button_padding = egui::vec2(18.0, 4.0);
                crate::theme::bare_buttons(ui);
                record.plain(ui, true, page.widget(), button)
            });
            let tab = response.response.rect;
            // The button brings the room and the presses, the title is written
            // as on the game's paper (`theme.rs`).
            if open {
                ui.painter().add(crate::theme::tab(ui.ctx(), tab));
            }
            let bright = open || ui.rect_contains_pointer(tab);
            let ink = if bright { egui::Color32::WHITE } else { crate::theme::ON_COLOUR.gamma_multiply(0.94) };
            crate::theme::outlined(ui.painter(), tab.center() - title.size() / 2.0, &title, ink);
            if response.inner {
                actions.push(Action::Navigate(page));
            }
        }
    });
}
