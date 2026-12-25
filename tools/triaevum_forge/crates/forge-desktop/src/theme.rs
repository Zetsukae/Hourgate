// Copyright TriAevum contributors
// SPDX-License-Identifier: GPL-3.0-or-later

//! The window's look, shared with the in-game menu (tools/oot3d/ui_menu): the
//! pages on a strip of torn paper whose end rolls up, the open one a red-brown
//! block, a page of carved wood, pointed plates for what can be pressed, gold
//! for what is chosen and a white glow for the cursor. The Forge background
//! art shows beside them. Paper, wood and plates are painted by ui_menu/art/paint_menu_art.py: no
//! picture of the game is shipped.

use eframe::egui::{
    self, pos2, vec2, Color32, CornerRadius, FontFamily, Frame, Margin, Pos2, Rect, Shape, Stroke, Vec2,
};

/// The owner's artwork (tools/triaevum_release/branding).
#[cfg(not(feature = "title-mm3d"))]
const BACKGROUND_JPEG: &[u8] = include_bytes!("../../../../triaevum_release/branding/masters/forge_background.jpg");
#[cfg(not(feature = "title-mm3d"))]
const WINDOW_ICON_PNG: &[u8] = include_bytes!("../../../../triaevum_release/branding/forge/forge_window_icon.png");
/// The MM3D Forge's artwork (titles/mm3d/branding, supplied by the project
/// owner 2026-11-08): Clock Town under the falling moon, the steel Majora's
/// Mask.
#[cfg(feature = "title-mm3d")]
const BACKGROUND_JPEG: &[u8] = include_bytes!("../../../../../titles/mm3d/branding/masters/forge_background.jpg");
#[cfg(feature = "title-mm3d")]
const WINDOW_ICON_PNG: &[u8] = include_bytes!("../../../../../titles/mm3d/branding/forge/forge_window_icon.png");

const PAPER_PNG: &[u8] = include_bytes!("../assets/paper_band.png");
const WOOD_JPEG: &[u8] = include_bytes!("../assets/wood.jpg");
/// The plates and the scrollwork, and where each lies on the sheet (texels).
const PARTS_PNG: &[u8] = include_bytes!("../assets/parts.png");
const PARTS_SIZE: Vec2 = vec2(1024.0, 380.0);
const PLAQUE: [f32; 4] = [2.0, 196.0, 440.0, 120.0];
const PLAQUE_GOLD: [f32; 4] = [446.0, 196.0, 440.0, 120.0];
const PLAQUE_RING: [f32; 4] = [390.0, 2.0, 480.0, 160.0];
const RED_BLOCK: [f32; 4] = [2.0, 2.0, 300.0, 190.0];
const RULE_END: [f32; 4] = [486.0, 320.0, 48.0, 40.0];
const VINE_DOWN: [f32; 4] = [306.0, 2.0, 80.0, 168.0];
const VINE_ACROSS: [f32; 4] = [2.0, 320.0, 480.0, 56.0];
/// Texels of a plate's body and of its pointed end.
const PLATE_TALL: f32 = 104.0;
const PLATE_POINT: f32 = 60.0;
/// Points of the window to one texel of the scrollwork.
const CARVED: f32 = 0.36;
/// The room the scrollwork takes at a page's left side.
pub const CARVED_SIDE: f32 = 80.0 * CARVED;
/// In the paper's texels: its height above the torn edge, and its end that
/// rolls up, which is never stretched or repeated.
const PAPER_BODY: f32 = 168.0;
const PAPER_CURL: f32 = 420.0;

/// The Master Sword in the art, as fractions of its width and height: the
/// crop keeps it in view.
#[cfg(not(feature = "title-mm3d"))]
const FOCUS: Vec2 = vec2(0.775, 0.45);
/// The clock tower's face in the MM3D art (the moon is above and left of it):
/// the crop keeps the clock in view as the OoT3D crop keeps the sword (anchor
/// confirmed by the owner 2026-11-08).
#[cfg(feature = "title-mm3d")]
const FOCUS: Vec2 = vec2(0.84, 0.40);
/// Where the sword lands across a window narrower than the art: near the
/// right edge, beside the page panel once the window is wide.
const FOCUS_TARGET_X: f32 = 0.80;
/// Below this width the page panel takes the whole width; above it the panel
/// keeps 62 % and the art shows on the right.
const WIDE_PANEL: f32 = 600.0;

pub const BASE: Color32 = Color32::from_rgb(16, 11, 7);
pub const TEXT: Color32 = Color32::from_rgb(243, 236, 222);
pub const TEXT_STRONG: Color32 = Color32::WHITE;
pub const TEXT_WEAK: Color32 = Color32::from_rgb(198, 183, 160);
/// Section titles, as in the game's menu.
pub const ACCENT: Color32 = Color32::from_rgb(226, 190, 118);
/// What is chosen or running.
pub const GOLD: Color32 = Color32::from_rgb(232, 184, 82);
/// The block of the open page, and of what is selected.
pub const RED: Color32 = Color32::from_rgb(122, 46, 30);
pub const ON_COLOUR: Color32 = Color32::from_rgb(250, 244, 230);
pub const WARN: Color32 = Color32::from_rgb(255, 190, 92);
pub const ERROR: Color32 = Color32::from_rgb(255, 150, 130);

/// The ground of a question.
pub const PANEL: Color32 = Color32::from_rgb(27, 18, 12);
const FIELD: Color32 = Color32::from_rgb(14, 9, 6);
/// A recess in the wood: boxes, fields and lists.
const SLOT: Color32 = Color32::from_rgb(25, 18, 13);
/// The thin brown frame of a slot.
const LINE: Color32 = Color32::from_rgb(124, 94, 62);
/// The writing on gold, and the dark line round light writing on the paper.
pub const INK: Color32 = Color32::from_rgb(28, 16, 7);
/// The lightest a plate gets.
#[cfg(test)]
const PLATE: Color32 = Color32::from_rgb(34, 26, 20);

/// Every colour a page reads from the visuals (weak text, warnings, errors)
/// is chosen for the dark panel.
pub fn visuals() -> egui::Visuals {
    let mut visuals = egui::Visuals::dark();
    visuals.panel_fill = BASE;
    visuals.window_fill = PANEL;
    visuals.window_stroke = Stroke::new(2.0, LINE);
    visuals.window_corner_radius = CornerRadius::ZERO;
    visuals.menu_corner_radius = CornerRadius::ZERO;
    visuals.extreme_bg_color = FIELD;
    visuals.faint_bg_color = Color32::from_rgb(38, 26, 17);
    visuals.code_bg_color = FIELD;
    visuals.hyperlink_color = GOLD;
    visuals.warn_fg_color = WARN;
    visuals.error_fg_color = ERROR;
    visuals.weak_text_color = Some(TEXT_WEAK);
    visuals.selection.bg_fill = RED;
    visuals.selection.stroke = Stroke::new(1.0, ON_COLOUR);
    visuals.text_cursor.stroke = Stroke::new(2.0, GOLD);
    let widgets = &mut visuals.widgets;
    let set = |widget: &mut egui::style::WidgetVisuals, fill: Color32, line: Stroke, text: Color32| {
        widget.bg_fill = fill;
        widget.weak_bg_fill = fill;
        widget.corner_radius = CornerRadius::ZERO;
        widget.bg_stroke = line;
        widget.fg_stroke = Stroke::new(1.0, text);
    };
    set(&mut widgets.noninteractive, PANEL, Stroke::new(1.0, Color32::from_rgb(78, 58, 38)), TEXT);
    set(&mut widgets.inactive, SLOT, Stroke::new(1.0, LINE), TEXT);
    set(&mut widgets.hovered, Color32::from_rgb(44, 32, 23), Stroke::new(1.5, Color32::WHITE), TEXT_STRONG);
    set(&mut widgets.active, Color32::from_rgb(40, 27, 18), Stroke::new(1.5, Color32::WHITE), TEXT_STRONG);
    set(&mut widgets.open, SLOT, Stroke::new(1.0, GOLD), TEXT_STRONG);
    visuals
}

/// The bold face of the window's font (`fonts.rs`).
pub fn bold() -> FontFamily {
    FontFamily::Name("bold".into())
}

/// The room of the tabs along the top edge; the art shows through.
pub fn strip_frame(margin: Margin) -> Frame {
    Frame::new().inner_margin(margin)
}

/// The footer with the status and the primary action.
pub fn footer_frame(margin: Margin) -> Frame {
    Frame::new().inner_margin(margin)
}

/// The line between the page and the footer.
pub fn edge_stroke() -> Stroke {
    Stroke::new(1.0, LINE)
}

/// Buttons that bring their own shape: none of the theme's.
pub fn bare_buttons(ui: &mut egui::Ui) {
    let widgets = &mut ui.visuals_mut().widgets;
    for widget in [&mut widgets.inactive, &mut widgets.hovered, &mut widgets.active] {
        widget.weak_bg_fill = Color32::TRANSPARENT;
        widget.bg_stroke = Stroke::NONE;
    }
}

/// The sheet of plates, left where every page finds it.
fn parts(context: &egui::Context) -> Option<egui::TextureHandle> {
    context.data(|data| data.get_temp(egui::Id::new("forge-parts")))
}

/// A piece of the sheet of plates.
fn part(sheet: &egui::TextureHandle, [x, y, width, height]: [f32; 4], place: Rect, tint: Color32) -> Shape {
    let uv = Rect::from_min_size(pos2(x / PARTS_SIZE.x, y / PARTS_SIZE.y), vec2(width / PARTS_SIZE.x, height / PARTS_SIZE.y));
    Shape::image(sheet.id(), place, uv, tint)
}

/// A plate of the sheet over `rect`: its pointed ends keep their shape, the
/// middle is as long as it has to be. `reach`: what lies around its body.
fn stretched(sheet: &egui::TextureHandle, cell: [f32; 4], reach: f32, rect: Rect, tint: Color32) -> Shape {
    let scale = rect.height() / PLATE_TALL;
    let rect = rect.expand(reach * scale);
    let cap = PLATE_POINT + reach;
    let end = (cap * scale).min(rect.width() / 2.0);
    let [x, y, width, height] = cell;
    let (left, right) = (rect.left() + end, rect.right() - end);
    let pieces = [
        ([x, y, cap, height], rect.left()..=left),
        ([x + cap, y, width - 2.0 * cap, height], left..=right),
        ([x + width - cap, y, cap, height], right..=rect.right()),
    ];
    let place = |across| Rect::from_x_y_ranges(across, rect.y_range());
    Shape::Vec(pieces.into_iter().map(|(cell, across)| part(sheet, cell, place(across), tint)).collect())
}

/// A button as the game draws it: a dark pointed plate, a gold one for what is
/// chosen, and the white glow round it while the pointer or the keys are on it.
pub fn plate(ui: &mut egui::Ui, enabled: bool, chosen: bool, button: egui::Button) -> egui::Response {
    // The glow reaches past the edge of a page that scrolls.
    let clip = ui.clip_rect();
    let painter = ui.painter().with_clip_rect(clip.expand2(vec2(12.0, 0.0)));
    let under = painter.add(Shape::Noop);
    // Not in a scope of its own: that hides the width from a row that wraps.
    let style = ui.style().clone();
    bare_buttons(ui);
    ui.spacing_mut().button_padding = vec2(PLATE_PADDING, 5.0);
    ui.spacing_mut().interact_size.y = 32.0;
    let selection = &mut ui.visuals_mut().selection;
    (selection.bg_fill, selection.stroke) = (Color32::TRANSPARENT, Stroke::new(1.0, INK));
    let response = ui.add_enabled(enabled, button.selected(chosen));
    ui.set_style(style);
    if let Some(sheet) = parts(ui.ctx()) {
        let tint = Color32::WHITE.gamma_multiply(if enabled { 1.0 } else { 0.55 });
        let cell = if chosen { PLAQUE_GOLD } else { PLAQUE };
        let mut shapes = vec![stretched(&sheet, cell, 8.0, response.rect, tint)];
        if enabled && (response.hovered() || response.has_focus()) {
            shapes.push(stretched(&sheet, PLAQUE_RING, 28.0, response.rect, Color32::WHITE));
        }
        painter.set(under, Shape::Vec(shapes));
    }
    response
}

/// The room beside a plate's title.
pub const PLATE_PADDING: f32 = 22.0;

/// A choice to tick: a small recess with a gold mark.
pub fn tick(ui: &mut egui::Ui, enabled: bool, on: &mut bool, text: impl Into<String>) -> egui::Response {
    ui.scope(|ui| {
        ui.spacing_mut().icon_width = 20.0;
        ui.spacing_mut().icon_width_inner = 13.0;
        ui.spacing_mut().icon_spacing = 9.0;
        let widgets = &mut ui.visuals_mut().widgets;
        for widget in [&mut widgets.inactive, &mut widgets.hovered, &mut widgets.active] {
            widget.bg_fill = SLOT;
            widget.fg_stroke = Stroke::new(3.0, GOLD);
        }
        widgets.inactive.bg_stroke = Stroke::new(1.5, LINE);
        ui.add_enabled(enabled, egui::Checkbox::new(on, egui::RichText::new(text).color(TEXT)))
    })
    .inner
}

/// A recess with cut corners, as on the game's System page; `line` is the
/// colour of its rim where it has something to say.
pub fn slot<R>(ui: &mut egui::Ui, line: Option<Color32>, body: impl FnOnce(&mut egui::Ui) -> R) -> egui::InnerResponse<R> {
    let under = ui.painter().add(Shape::Noop);
    let inner = Frame::new().inner_margin(Margin::symmetric(16, 12)).show(ui, body);
    let rect = inner.response.rect;
    let cut = |by: f32| {
        let (rect, corner) = (rect.shrink(by), 12.0 - by * 0.41);
        vec![
            pos2(rect.left() + corner, rect.top()),
            pos2(rect.right() - corner, rect.top()),
            pos2(rect.right(), rect.top() + corner),
            pos2(rect.right(), rect.bottom() - corner),
            pos2(rect.right() - corner, rect.bottom()),
            pos2(rect.left() + corner, rect.bottom()),
            pos2(rect.left(), rect.bottom() - corner),
            pos2(rect.left(), rect.top() + corner),
        ]
    };
    let shapes = vec![
        Shape::closed_line(cut(0.0), Stroke::new(2.0, Color32::from_black_alpha(110))),
        Shape::convex_polygon(cut(1.5), SLOT, Stroke::new(1.8, line.unwrap_or(LINE))),
    ];
    ui.painter().set(under, Shape::Vec(shapes));
    inner
}

/// The fine line that rolls up at both ends, under a title.
pub fn rule(ui: &mut egui::Ui) {
    let width = ui.available_width().min(300.0);
    ui.add_space(-4.0);
    let (rect, _) = ui.allocate_exact_size(vec2(width, 17.0), egui::Sense::hover());
    let Some(sheet) = parts(ui.ctx()) else { return };
    const SCALE: f32 = 0.42;
    let end = vec2(RULE_END[2], RULE_END[3]) * SCALE;
    let line = rect.top() + 12.0 * SCALE;
    let [x, y, w, h] = RULE_END;
    let ends = [([x, y, w, h], rect.left()), ([x + w, y, -w, h], rect.right() - end.x)];
    for (cell, left) in ends {
        ui.painter().add(part(&sheet, cell, Rect::from_min_size(pos2(left, rect.top()), end), Color32::WHITE));
    }
    let across = rect.left() + end.x - 0.5..=rect.right() - end.x + 0.5;
    ui.painter().hline(across, line, Stroke::new(3.0 * SCALE, Color32::from_rgb(158, 138, 108)));
}

/// The scrollwork between two parts of a page.
pub fn divider(ui: &mut egui::Ui) {
    let size = vec2(VINE_ACROSS[2], VINE_ACROSS[3]) * CARVED;
    let (rect, _) = ui.allocate_exact_size(size, egui::Sense::hover());
    if let Some(sheet) = parts(ui.ctx()) {
        ui.painter().add(part(&sheet, VINE_ACROSS, rect, Color32::WHITE));
    }
}

/// A section title, as in the game's menu.
pub fn heading(ui: &mut egui::Ui, text: &str) {
    ui.add(egui::Label::new(egui::RichText::new(text).size(19.0).family(bold()).color(ACCENT)).wrap());
}

/// The red-brown block of the open page: it hangs from the window's edge and
/// a little over the paper's.
pub fn tab(context: &egui::Context, tab: Rect) -> Shape {
    let top = if tab.top() < 20.0 { 0.0 } else { tab.top() };
    let place = Rect::from_min_max(pos2(tab.left(), top), pos2(tab.right(), tab.bottom() + 5.0));
    match parts(context) {
        Some(sheet) => part(&sheet, RED_BLOCK, place, Color32::WHITE),
        None => Shape::rect_filled(place, 0.0, RED),
    }
}

/// Light writing with the game's dark line round it, for the paper.
pub fn outlined(painter: &egui::Painter, at: Pos2, text: &std::sync::Arc<egui::Galley>, colour: Color32) {
    for (x, y) in [(-1.0, -1.0), (0.0, -1.4), (1.0, -1.0), (1.4, 0.0), (1.0, 1.0), (0.0, 1.6), (-1.0, 1.0), (-1.4, 0.0)] {
        painter.galley_with_override_text_color(at + vec2(x, y), text.clone(), INK.gamma_multiply(0.75));
    }
    painter.galley_with_override_text_color(at, text.clone(), colour);
}

/// The page panel's outer width for `available` points: all of it on a small
/// window, 62 % (at least `WIDE_PANEL`) on a wide one.
pub fn panel_width(available: f32) -> f32 {
    if available <= WIDE_PANEL {
        available
    } else {
        (available * 0.62).max(WIDE_PANEL)
    }
}

/// The part of the art (UV coordinates) that covers `window`: scaled to fill
/// it without stretching, cropped around the sword.
pub fn cover_uv(image: Vec2, window: Vec2) -> Rect {
    let scale = (window.x / image.x).max(window.y / image.y);
    let visible = (window / scale).min(image);
    let left = (FOCUS.x * image.x - FOCUS_TARGET_X * visible.x).clamp(0.0, image.x - visible.x);
    let top = (FOCUS.y * image.y - 0.5 * visible.y).clamp(0.0, image.y - visible.y);
    Rect::from_min_size(pos2(left / image.x, top / image.y), visible / image)
}

/// The window icon (the Forge icon); the platform's default icon if the
/// compiled-in image could not be decoded.
pub fn window_icon() -> egui::IconData {
    eframe::icon_data::from_png_bytes(WINDOW_ICON_PNG).unwrap_or_default()
}

/// How far the glass under the window's marks is out of focus, in pixels of
/// the small copies; about five points on the screen.
const SOFTNESS: f32 = 2.0;

/// The background art, uploaded once.
pub struct Backdrop {
    art: Option<egui::TextureHandle>,
    paper: Option<egui::TextureHandle>,
    wood: Option<egui::TextureHandle>,
    /// The art and the paper out of focus, for `glass`.
    soft_art: Option<egui::TextureHandle>,
    soft_paper: Option<egui::TextureHandle>,
}

/// `picture` out of focus and at a quarter of its size: nothing sharp is left
/// to lose. Expects premultiplied alpha, so that no colour bleeds from the
/// clear parts.
fn soften(picture: &egui::ColorImage) -> egui::ColorImage {
    let [width, height] = picture.size.map(|side| side as u32);
    let bytes = picture.pixels.iter().flat_map(|pixel| pixel.to_array()).collect();
    let whole = image::RgbaImage::from_raw(width, height, bytes).unwrap_or_default();
    let filter = image::imageops::FilterType::Triangle;
    let small = image::imageops::resize(&whole, (width / 4).max(1), (height / 4).max(1), filter);
    let soft = image::imageops::blur(&small, SOFTNESS);
    egui::ColorImage::from_rgba_premultiplied([soft.width() as usize, soft.height() as usize], soft.as_raw())
}

/// The part of a picture's `piece` inside `area`, with its UV coordinates.
fn clip((place, uv): (Rect, Rect), area: Rect) -> Option<(Rect, Rect)> {
    let inside = place.intersect(area);
    let at = |point: Pos2| uv.min + (point - place.min) / place.size() * uv.size();
    inside.is_positive().then(|| (inside, Rect { min: at(inside.min), max: at(inside.max) }))
}

impl Backdrop {
    /// Installs the theme and uploads the picture.
    pub fn install(context: &egui::Context) -> Self {
        context.set_theme(egui::ThemePreference::Dark);
        context.set_visuals_of(egui::Theme::Dark, visuals());
        context.all_styles_mut(|style| {
            use egui::{FontId, TextStyle};
            let sizes = [
                (TextStyle::Small, 14.0, FontFamily::Proportional),
                (TextStyle::Body, 16.0, FontFamily::Proportional),
                (TextStyle::Button, 16.0, FontFamily::Proportional),
                (TextStyle::Monospace, 14.0, FontFamily::Monospace),
                (TextStyle::Heading, 22.0, bold()),
            ];
            style.spacing.button_padding = vec2(10.0, 5.0);
            style.text_styles = sizes.into_iter().map(|(text, size, family)| (text, FontId::new(size, family))).collect();
        });
        let decode = |bytes: &[u8], format: image::ImageFormat| {
            let picture = image::load_from_memory_with_format(bytes, format).ok()?.into_rgba8();
            let size = [picture.width() as usize, picture.height() as usize];
            Some(egui::ColorImage::from_rgba_unmultiplied(size, picture.as_raw()))
        };
        let art = decode(BACKGROUND_JPEG, image::ImageFormat::Jpeg);
        let paper = decode(PAPER_PNG, image::ImageFormat::Png);
        let soft = |name: &str, picture: &Option<egui::ColorImage>| {
            Some(context.load_texture(name, soften(picture.as_ref()?), egui::TextureOptions::LINEAR))
        };
        let (soft_art, soft_paper) = (soft("forge-background-soft", &art), soft("forge-paper-soft", &paper));
        let load = |name: &str, picture: Option<egui::ColorImage>| {
            let options =
                egui::TextureOptions { mipmap_mode: Some(egui::TextureFilter::Linear), ..egui::TextureOptions::LINEAR };
            Some(context.load_texture(name, picture?, options))
        };
        if let Some(sheet) = load("forge-parts", decode(PARTS_PNG, image::ImageFormat::Png)) {
            context.data_mut(|data| data.insert_temp(egui::Id::new("forge-parts"), sheet));
        }
        Self {
            art: load("forge-background", art),
            paper: load("forge-paper", paper),
            wood: load("forge-wood", decode(WOOD_JPEG, image::ImageFormat::Jpeg)),
            soft_art,
            soft_paper,
        }
    }

    /// Where the wood's picture goes to cover `rect`, with the UV coordinates:
    /// one size of grain in every window, mirrored beyond the picture.
    fn planks(size: Vec2, rect: Rect) -> Vec<(Rect, Rect)> {
        let mut pieces = Vec::new();
        for row in 0..(rect.height() / size.y).ceil() as i32 {
            for column in 0..(rect.width() / size.x).ceil() as i32 {
                let place = Rect::from_min_size(rect.min + vec2(column as f32, row as f32) * size, size);
                let ends = |index: i32| if index % 2 == 0 { (0.0, 1.0) } else { (1.0, 0.0) };
                let ((u0, u1), (v0, v1)) = (ends(column), ends(row));
                pieces.extend(clip((place, Rect { min: pos2(u0, v0), max: pos2(u1, v1) }), rect));
            }
        }
        pieces
    }

    /// The page: carved wood from the window's top to its bottom, with the
    /// art beside it on a wide window.
    pub fn page(&self, context: &egui::Context, rect: Rect, window: Rect, carved: bool) -> Shape {
        let mut shapes = vec![Shape::rect_filled(rect, 0.0, PANEL)];
        if let Some(wood) = &self.wood {
            let pieces = Self::planks(wood.size_vec2(), rect);
            shapes.extend(pieces.into_iter().map(|(place, uv)| Shape::image(wood.id(), place, uv, Color32::WHITE)));
        }
        if let Some(sheet) = parts(context).filter(|_| carved) {
            let size = vec2(VINE_DOWN[2], VINE_DOWN[3]) * CARVED;
            let mut top = rect.top();
            while top < rect.bottom() {
                let place = Rect::from_min_size(pos2(rect.left() + 5.0, top), size);
                shapes.push(part(&sheet, VINE_DOWN, place, Color32::WHITE));
                top += size.y;
            }
        }
        if rect.right() < window.right() {
            let shade = Rect::from_min_size(rect.right_top(), vec2(16.0, rect.height()));
            let dark = [Color32::from_black_alpha(150), Color32::TRANSPARENT];
            shapes.push(Shape::gradient_rect(shade, egui::Direction::LeftToRight, dark));
            shapes.push(Shape::vline(rect.right() - 1.0, rect.y_range(), Stroke::new(2.0, LINE)));
        }
        Shape::Vec(shapes)
    }

    /// Lets the text run out into the wood of `page` where it goes on above or
    /// below `area`.
    pub fn fade_cut_edges(&self, ui: &egui::Ui, page: Rect, area: Rect, above: f32, below: f32) {
        const SIZE: f32 = 22.0;
        let Some(wood) = &self.wood else { return };
        let area = area.expand2(vec2(12.0, 0.0));
        for (hidden, edge, inner) in [
            (above, area.top()..=area.top() + SIZE, area.top() + SIZE),
            (below, area.bottom() - SIZE..=area.bottom(), area.bottom() - SIZE),
        ] {
            if hidden <= 0.5 {
                continue;
            }
            let strength = (hidden / SIZE).min(1.0);
            let strip = Rect::from_x_y_ranges(area.x_range(), edge);
            for (place, uv) in Self::planks(wood.size_vec2(), page).into_iter().filter_map(|piece| clip(piece, strip)) {
                let mut mesh = egui::Mesh::with_texture(wood.id());
                mesh.add_rect_with_uv(place, uv, Color32::WHITE);
                for vertex in &mut mesh.vertices {
                    let cover = (vertex.pos.y - inner).abs() / SIZE * strength;
                    vertex.color = Color32::WHITE.gamma_multiply(cover.clamp(0.0, 1.0));
                }
                ui.painter().add(Shape::mesh(mesh));
            }
        }
    }

    /// The torn paper behind the tabs, from the window's top left corner; its
    /// torn edge is at `bottom`. Its end rolls up just past `right`, or it
    /// runs off a window that has no room for that.
    pub fn band(&self, window: Rect, right: f32, bottom: f32) -> Shape {
        let Some(paper) = &self.paper else {
            return Shape::rect_filled(Rect::from_min_max(window.min, pos2(window.right(), bottom)), 0.0, LINE);
        };
        let pieces = Self::band_pieces(paper.size_vec2(), window, right, bottom);
        Shape::Vec(pieces.into_iter().map(|(place, uv)| Shape::image(paper.id(), place, uv, Color32::WHITE)).collect())
    }

    /// Where the paper's picture of `size` goes, with the UV coordinates.
    fn band_pieces(size: Vec2, window: Rect, right: f32, bottom: f32) -> Vec<(Rect, Rect)> {
        let scale = (bottom - window.top()) / PAPER_BODY;
        let (curl, height) = (PAPER_CURL * scale, size.y * scale);
        let ends = right + curl * 0.42 <= window.right();
        let body = if ends { right + curl * 0.42 - curl } else { window.right() };
        let mut pieces = Vec::new();
        let mut piece = |left: f32, width: f32, from: f32, to: f32| {
            let place = Rect::from_min_size(pos2(left, window.top()), vec2(width, height));
            let uv = Rect { min: pos2(from / size.x, 0.0), max: pos2(to / size.x, 1.0) };
            pieces.push((place, uv));
        };
        // The straight part, repeated from the curl towards the left; every
        // second piece is mirrored, so that the torn edge goes on.
        let (straight, mut at, mut mirrored) = (size.x - PAPER_CURL, body, false);
        let whole = straight * scale;
        while at > window.left() {
            let width = whole.min(at - window.left());
            if mirrored {
                piece(at - width, width, width / scale, 0.0);
            } else {
                piece(at - width, width, straight - width / scale, straight);
            }
            mirrored = !mirrored;
            at -= width;
        }
        if ends {
            piece(body, curl, size.x - PAPER_CURL, size.x);
        }
        pieces
    }

    /// What `paint` and `band` show inside `area`, out of focus. Only its
    /// lower left corner is round, by `round`.
    pub fn glass(&self, area: Rect, round: u8, window: Rect, right: f32, bottom: f32) -> Shape {
        let mut shapes = Vec::new();
        let mut add = |texture: &egui::TextureHandle, piece: (Rect, Rect)| {
            let Some((place, uv)) = clip(piece, area) else { return };
            let corner = place.left() <= area.left() && place.bottom() >= area.bottom();
            let radius = egui::CornerRadius { sw: if corner { round } else { 0 }, ..egui::CornerRadius::ZERO };
            let shape = egui::epaint::RectShape::filled(place, radius, Color32::WHITE);
            shapes.push(Shape::Rect(shape.with_texture(texture.id(), uv)));
        };
        if let (Some(art), Some(soft)) = (&self.art, &self.soft_art) {
            add(soft, (window, cover_uv(art.size_vec2(), window.size())));
        }
        if let (Some(paper), Some(soft)) = (&self.paper, &self.soft_paper) {
            for piece in Self::band_pieces(paper.size_vec2(), window, right, bottom) {
                add(soft, piece);
            }
        }
        Shape::Vec(shapes)
    }

    /// Paints the art over `rect`, or the plain base colour without it.
    pub fn paint(&self, painter: &egui::Painter, rect: Rect) {
        painter.rect_filled(rect, 0.0, BASE);
        if let Some(texture) = &self.art {
            painter.image(texture.id(), rect, cover_uv(texture.size_vec2(), rect.size()), Color32::WHITE);
        }
        // Darker towards the page, clear at the right, as in the game.
        let left = Rect::from_min_size(rect.min, vec2(rect.width() * 0.75, rect.height()));
        let shade = Color32::from_rgba_unmultiplied(5, 7, 10, 158);
        painter.add(Shape::gradient_rect(left, egui::Direction::LeftToRight, [shade, Color32::TRANSPARENT]));
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    const ART: Vec2 = vec2(1672.0, 941.0);

    fn sword_x(window: Vec2) -> f32 {
        let uv = cover_uv(ART, window);
        (FOCUS.x - uv.min.x) / uv.width() * window.x
    }

    #[test]
    fn a_clipped_picture_stays_in_its_place() {
        let whole = Rect::from_min_size(Pos2::ZERO, vec2(200.0, 100.0));
        let area = Rect::from_min_max(pos2(150.0, 0.0), pos2(250.0, 50.0));
        let mirrored = Rect { min: pos2(1.0, 0.0), max: pos2(0.0, 1.0) };
        let (place, uv) = clip((whole, mirrored), area).unwrap();
        assert_eq!(place, Rect::from_min_max(pos2(150.0, 0.0), pos2(200.0, 50.0)));
        assert_eq!((uv.min, uv.max), (pos2(0.25, 0.0), pos2(0.0, 0.5)));
        assert_eq!(clip((whole, mirrored), area.translate(vec2(100.0, 0.0))), None);
    }

    #[test]
    fn softening_smooths_an_edge_and_keeps_the_colours() {
        let mut picture = egui::ColorImage::filled([64, 64], Color32::BLACK);
        for (index, pixel) in picture.pixels.iter_mut().enumerate() {
            if index % 64 >= 32 {
                *pixel = Color32::WHITE;
            }
        }
        let soft = soften(&picture);
        let row = &soft.pixels[8 * 16..9 * 16];
        assert_eq!(soft.size, [16, 16]);
        assert!(row[0].r() < 8 && row[15].r() > 247, "{row:?}");
        assert!(row.windows(2).all(|pair| pair[0].r() <= pair[1].r()) && row[7].r() > 40 && row[8].r() < 215, "{row:?}");
    }

    #[test]
    fn the_art_covers_without_stretching() {
        for window in [vec2(720.0, 560.0), vec2(400.0, 560.0), vec2(1920.0, 1000.0), vec2(2560.0, 600.0)] {
            let uv = cover_uv(ART, window);
            assert!(uv.min.x >= 0.0 && uv.min.y >= 0.0 && uv.max.x <= 1.0001 && uv.max.y <= 1.0001, "{window:?}");
            let aspect = uv.width() * ART.x / (uv.height() * ART.y);
            assert!((aspect - window.x / window.y).abs() < 0.01, "{window:?}");
        }
    }

    #[test]
    fn the_sword_stays_in_view_beside_a_wide_page() {
        // A wide window: the sword is right of the page panel.
        for window in [vec2(1280.0, 700.0), vec2(1920.0, 1000.0), vec2(1100.0, 620.0)] {
            let panel = panel_width(window.x - 16.0) + 8.0;
            let x = sword_x(window);
            assert!(x > panel && x < window.x, "{window:?}: sword at {x}, panel to {panel}");
        }
        // A narrow one still shows it, near the right edge.
        for window in [vec2(720.0, 560.0), vec2(400.0, 560.0)] {
            let x = sword_x(window);
            assert!(x > window.x * 0.5 && x < window.x, "{window:?}: sword at {x}");
        }
    }

    #[test]
    fn the_art_is_compiled_in() {
        let art = image::load_from_memory_with_format(BACKGROUND_JPEG, image::ImageFormat::Jpeg).unwrap();
        assert_eq!((art.width(), art.height()), (1672, 941));
        let icon = window_icon();
        assert_eq!((icon.width, icon.height), (256, 256));
    }

    /// The MM3D Forge carries its own art (titles/mm3d/branding), not OoT3D's.
    #[cfg(feature = "title-mm3d")]
    #[test]
    fn the_mm3d_forge_compiles_in_its_own_art() {
        const OOT3D_BACKGROUND: &[u8] =
            include_bytes!("../../../../triaevum_release/branding/masters/forge_background.jpg");
        const OOT3D_ICON: &[u8] = include_bytes!("../../../../triaevum_release/branding/forge/forge_window_icon.png");
        assert_ne!(BACKGROUND_JPEG, OOT3D_BACKGROUND);
        assert_ne!(WINDOW_ICON_PNG, OOT3D_ICON);
        let art = image::load_from_memory_with_format(BACKGROUND_JPEG, image::ImageFormat::Jpeg).unwrap();
        assert_eq!((art.width(), art.height()), (1672, 941));
        let icon = image::load_from_memory_with_format(WINDOW_ICON_PNG, image::ImageFormat::Png).unwrap();
        assert_eq!((icon.width(), icon.height()), (256, 256));
        assert_eq!(FOCUS, vec2(0.84, 0.40));
    }

    fn linear(channel: u8) -> f64 {
        let c = channel as f64 / 255.0;
        if c <= 0.04045 {
            c / 12.92
        } else {
            ((c + 0.055) / 1.055).powf(2.4)
        }
    }

    fn luminance(color: [u8; 3]) -> f64 {
        0.2126 * linear(color[0]) + 0.7152 * linear(color[1]) + 0.0722 * linear(color[2])
    }

    fn contrast(a: [u8; 3], b: [u8; 3]) -> f64 {
        let (a, b) = (luminance(a), luminance(b));
        (a.max(b) + 0.05) / (a.min(b) + 0.05)
    }

    fn rgb(color: Color32) -> [u8; 3] {
        [color.r(), color.g(), color.b()]
    }

    #[test]
    fn text_meets_wcag_aa_on_the_panel_and_the_colours() {
        // The lightest spot of the wood.
        let wood = image::load_from_memory_with_format(WOOD_JPEG, image::ImageFormat::Jpeg).unwrap().into_rgb8();
        let grain = wood.pixels().map(|pixel| pixel.0).max_by(|a, b| luminance(*a).total_cmp(&luminance(*b))).unwrap();
        for (name, color) in
            [("text", TEXT), ("weak text", TEXT_WEAK), ("titles", ACCENT), ("warning", WARN), ("error", ERROR)]
        {
            for (background, under) in [("wood", grain), ("box", rgb(SLOT)), ("question", rgb(PANEL))] {
                let ratio = contrast(rgb(color), under);
                assert!(ratio >= 4.5, "{name} on the {background}: {ratio:.2}:1");
            }
        }
        let widgets = visuals().widgets;
        let mut pairs = vec![
            ("text on a plate", TEXT, rgb(PLATE)),
            ("text on a button", TEXT, rgb(widgets.inactive.weak_bg_fill)),
            ("text on a hovered button", TEXT_STRONG, rgb(widgets.hovered.weak_bg_fill)),
        ];
        pairs.push(("the open tab's title", ON_COLOUR, rgb(RED)));
        // The other tabs' titles have a dark line round them.
        pairs.push(("a closed tab's title", ON_COLOUR, rgb(INK)));
        // The darkest of the gold plate's middle, where its title is.
        let sheet = image::load_from_memory_with_format(PARTS_PNG, image::ImageFormat::Png).unwrap().into_rgb8();
        assert_eq!(vec2(sheet.width() as f32, sheet.height() as f32), PARTS_SIZE);
        let [x, y, width, height] = PLAQUE_GOLD.map(|side| side as u32);
        let gold = image::imageops::crop_imm(&sheet, x + 60, y + 38, width - 120, height - 76).to_image();
        let gold = gold.pixels().map(|pixel| pixel.0).min_by(|a, b| luminance(*a).total_cmp(&luminance(*b))).unwrap();
        pairs.push(("the title of what is chosen", INK, gold));
        for (name, color, under) in pairs {
            let ratio = contrast(rgb(color), under);
            assert!(ratio >= 4.5, "{name}: {ratio:.2}:1");
        }
    }

    #[test]
    fn the_page_panel_leaves_room_on_wide_windows() {
        assert_eq!(panel_width(400.0), 400.0);
        assert_eq!(panel_width(600.0), 600.0);
        assert_eq!(panel_width(900.0), 600.0);
        assert!((panel_width(1600.0) - 992.0).abs() < 0.01);
    }
}
