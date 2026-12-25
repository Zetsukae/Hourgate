// Copyright TriAevum contributors
// SPDX-License-Identifier: GPL-3.0-or-later

//! The window without the system's title bar: the paper and the art reach its
//! top edge, which moves it, two small marks stand in the corner and the edges
//! resize it. A launcher has no use for the whole screen: nothing maximizes it.

use eframe::egui::{
    self, pos2, vec2, Color32, CornerRadius, CursorIcon, Pos2, Rect, ResizeDirection, Sense, Shape, Stroke, Vec2, ViewportCommand,
};

use crate::texts::{Msg, Texts};
use crate::theme;

const MARK: Vec2 = vec2(46.0, 36.0);
/// The marks' plate fills the window's top right corner; only its corner
/// towards the page is round.
const MARKS: Vec2 = vec2(MARK.x * 2.0, MARK.y);
const ROUND: CornerRadius = CornerRadius { nw: 0, ne: 0, sw: 12, se: 0 };
/// Below this width the marks get a row of their own above the tabs.
const OWN_ROW: f32 = 700.0;
/// The tabs' distance from the top edge.
const TOP: f32 = 16.0;
/// How far inside the window its edges are grabbed.
const EDGE: f32 = 5.0;
const CORNER: f32 = 14.0;

/// The marks' plate in the window's corner.
fn plate(window: Rect) -> Rect {
    Rect::from_min_size(pos2(window.right() - MARKS.x, window.top()), MARKS)
}

/// The page's ground under the plate, out of focus. Part of the page, so that
/// a dialog darkens it too; `right` and `bottom` are those of the paper.
pub fn glass(backdrop: &theme::Backdrop, window: Rect, right: f32, bottom: f32) -> Shape {
    backdrop.glass(plate(window), ROUND.sw, window, right, bottom)
}

/// The room of the tabs: beside the marks, or below them.
pub fn strip_margin(width: f32) -> egui::Margin {
    let own_row = width < OWN_ROW;
    egui::Margin {
        left: 16,
        right: if own_row { 16 } else { MARKS.x as i8 + 6 },
        top: if own_row { MARKS.y as i8 + 2 } else { TOP as i8 },
        bottom: 0,
    }
}

/// The part of the window that moves it, down to the paper's torn edge.
fn handle(window: Rect) -> Rect {
    let height = f32::from(strip_margin(window.width()).top) + 42.0;
    Rect::from_min_size(window.min, vec2(window.width(), height))
}

fn maximized(context: &egui::Context) -> bool {
    context.input(|input| input.viewport().maximized.unwrap_or(false) || input.viewport().fullscreen.unwrap_or(false))
}

/// The free top edge moves the window. Before the tabs, which stay above it.
pub fn drag(ui: &egui::Ui, window: Rect) {
    // With a click to tell apart, only a movement starts the drag, not the press.
    let response = ui.interact(handle(window), ui.id().with("title-bar"), Sense::CLICK | Sense::DRAG);
    if response.drag_started_by(egui::PointerButton::Primary) {
        ui.ctx().send_viewport_cmd(ViewportCommand::StartDrag);
    }
}

/// Which edge or corner `at` grabs.
fn edge(window: Rect, at: Pos2) -> Option<ResizeDirection> {
    if !window.contains(at) {
        return None;
    }
    let near = |distance: f32, reach: f32| distance < reach;
    let (left, right) = (at.x - window.left(), window.right() - at.x);
    let (top, bottom) = (at.y - window.top(), window.bottom() - at.y);
    if left.min(right).min(top).min(bottom) >= EDGE {
        return None;
    }
    use ResizeDirection::*;
    Some(match (near(top, CORNER), near(bottom, CORNER), near(left, CORNER), near(right, CORNER)) {
        (true, _, true, _) => NorthWest,
        (true, _, _, true) => NorthEast,
        (_, true, true, _) => SouthWest,
        (_, true, _, true) => SouthEast,
        (true, ..) => North,
        (_, true, ..) => South,
        (_, _, true, _) => West,
        _ => East,
    })
}

/// The marks and the edges, above the page and any dialog: a question on the
/// screen does not keep the window in its place.
pub fn show(context: &egui::Context, texts: &Texts, dialog_open: bool) {
    let window = context.content_rect();
    let maximized = maximized(context);
    let grabbed = context.input(|input| input.pointer.hover_pos()).filter(|_| !maximized).and_then(|at| edge(window, at));
    let plate = plate(window);
    egui::Area::new(egui::Id::new("window-marks")).order(egui::Order::Tooltip).fixed_pos(plate.min).show(context, |ui| {
        ui.allocate_exact_size(plate.size(), Sense::hover());
        ui.painter().rect_filled(plate, ROUND, Color32::from_black_alpha(125));
        for (index, label) in [Msg::WindowMinimize, Msg::WindowClose].into_iter().enumerate() {
            let rect = Rect::from_min_size(plate.min + vec2(MARK.x * index as f32, 0.0), MARK);
            // Not in the Tab order, as in a system's title bar.
            let response = ui.interact(rect, ui.id().with(index), Sense::CLICK);
            let label = texts.get(label);
            response.widget_info(|| egui::WidgetInfo::labeled(egui::WidgetType::Button, true, &label));
            ui.painter().add(mark(rect, index == 1, response.hovered() && grabbed.is_none()));
            if response.on_hover_text(label).clicked() && grabbed.is_none() {
                context.send_viewport_cmd(if index == 0 {
                    ViewportCommand::Minimized(true)
                } else {
                    ViewportCommand::Close
                });
            }
        }
    });
    let (pressed, at) = context.input(|input| (input.pointer.primary_pressed(), input.pointer.hover_pos()));
    if let Some(direction) = grabbed {
        use ResizeDirection::*;
        context.set_cursor_icon(match direction {
            North | South => CursorIcon::ResizeVertical,
            East | West => CursorIcon::ResizeHorizontal,
            NorthEast | SouthWest => CursorIcon::ResizeNeSw,
            NorthWest | SouthEast => CursorIcon::ResizeNwSe,
        });
        if pressed {
            context.send_viewport_cmd(ViewportCommand::BeginResize(direction));
        }
    } else if dialog_open && pressed && at.is_some_and(|at| handle(window).contains(at) && !plate.contains(at)) {
        // The dialog keeps the pointer from the page and its top edge.
        context.send_viewport_cmd(ViewportCommand::StartDrag);
    }
    if !maximized {
        let painter = context.layer_painter(egui::LayerId::new(egui::Order::Tooltip, egui::Id::new("window-frame")));
        painter.rect_stroke(window, 0.0, theme::edge_stroke(), egui::StrokeKind::Inside);
    }
}

/// A mark in thin strokes. Under the pointer its half of the plate lights up,
/// red for the cross.
fn mark(rect: Rect, close: bool, hovered: bool) -> Shape {
    let centre = pos2(rect.center().x.round(), rect.center().y.round());
    let at = |x: f32, y: f32| centre + vec2(x, y);
    let lines = if close {
        vec![[at(-4.5, -4.5), at(4.5, 4.5)], [at(4.5, -4.5), at(-4.5, 4.5)]]
    } else {
        vec![[at(-5.0, 0.5), at(5.0, 0.5)]]
    };
    let mut shapes = Vec::new();
    if hovered {
        let fill = if close { theme::RED } else { Color32::from_white_alpha(28) };
        shapes.push(Shape::rect_filled(rect, if close { CornerRadius::ZERO } else { ROUND }, fill));
    }
    let ink = if hovered { theme::ON_COLOUR } else { theme::ON_COLOUR.gamma_multiply(0.85) };
    shapes.extend(lines.into_iter().map(|line| Shape::line_segment(line, Stroke::new(1.5, ink))));
    Shape::Vec(shapes)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn every_edge_and_corner_resizes_and_the_page_does_not() {
        let window = Rect::from_min_size(Pos2::ZERO, vec2(1000.0, 620.0));
        for (at, expected) in [
            (pos2(500.0, 1.0), Some(ResizeDirection::North)),
            (pos2(500.0, 619.0), Some(ResizeDirection::South)),
            (pos2(1.0, 300.0), Some(ResizeDirection::West)),
            (pos2(999.0, 300.0), Some(ResizeDirection::East)),
            (pos2(10.0, 1.0), Some(ResizeDirection::NorthWest)),
            (pos2(999.0, 10.0), Some(ResizeDirection::NorthEast)),
            (pos2(1.0, 610.0), Some(ResizeDirection::SouthWest)),
            (pos2(995.5, 619.0), Some(ResizeDirection::SouthEast)),
            (pos2(10.0, 10.0), None),
            (pos2(500.0, 300.0), None),
            (pos2(-3.0, 300.0), None),
        ] {
            assert_eq!(edge(window, at), expected, "{at:?}");
        }
    }

    /// Runs the title bar on a window with `events`, one frame each, and gives
    /// back what it asked of the window.
    fn commands(dialog_open: bool, events: &[(f64, egui::Event)]) -> Vec<ViewportCommand> {
        let context = egui::Context::default();
        context.set_fonts(egui::FontDefinitions::empty());
        let window = Rect::from_min_size(Pos2::ZERO, vec2(1000.0, 620.0));
        let mut asked = Vec::new();
        let settle = [(0.0, None), (0.1, None)];
        for (time, event) in settle.into_iter().chain(events.iter().map(|(time, event)| (*time, Some(event.clone())))) {
            let input = egui::RawInput {
                screen_rect: Some(window),
                time: Some(time),
                events: event.into_iter().collect(),
                ..Default::default()
            };
            let output = context.run_ui(input, |ui| {
                drag(ui, window);
                if dialog_open {
                    egui::Modal::new(egui::Id::new("question")).show(ui.ctx(), |ui| ui.allocate_space(vec2(200.0, 100.0)));
                }
                show(ui.ctx(), &Texts::default(), dialog_open);
            });
            asked.extend(output.viewport_output.into_values().flat_map(|viewport| viewport.commands));
        }
        asked
    }

    fn button(at: Pos2, pressed: bool) -> egui::Event {
        let (button, modifiers) = (egui::PointerButton::Primary, egui::Modifiers::NONE);
        egui::Event::PointerButton { pos: at, button, pressed, modifiers }
    }

    fn click(at: Pos2, start: f64) -> Vec<(f64, egui::Event)> {
        vec![
            (start, egui::Event::PointerMoved(at)),
            (start + 0.02, button(at, true)),
            (start + 0.06, button(at, false)),
        ]
    }

    #[test]
    fn the_marks_minimize_and_close() {
        for (x, expected) in [
            (931.0, ViewportCommand::Minimized(true)),
            (977.0, ViewportCommand::Close),
        ] {
            for dialog_open in [false, true] {
                assert_eq!(commands(dialog_open, &click(pos2(x, 21.0), 1.0)), [expected.clone()], "{x}");
            }
        }
    }

    #[test]
    fn the_top_edge_moves_the_window_and_never_maximizes_it() {
        let at = pos2(700.0, 25.0);
        let moved = |x: f32| egui::Event::PointerMoved(pos2(x, 25.0));
        let drag = vec![(1.0, moved(700.0)), (1.1, button(at, true)), (1.2, moved(712.0)), (1.3, moved(730.0))];
        assert_eq!(commands(false, &drag), [ViewportCommand::StartDrag]);
        assert_eq!(commands(true, &drag), [ViewportCommand::StartDrag]);
        let twice = [click(at, 1.0), click(at, 1.12)].concat();
        assert_eq!(commands(false, &twice), []);
    }

    #[test]
    fn an_edge_resizes_before_a_mark_under_it_is_pressed() {
        let at = pos2(999.0, 1.0);
        let asked = commands(false, &click(at, 1.0));
        assert_eq!(asked, [ViewportCommand::BeginResize(ResizeDirection::NorthEast)]);
    }

    #[test]
    fn the_tabs_never_lie_under_the_marks() {
        for width in [360.0, 699.0, 700.0, 1000.0, 2560.0] {
            let margin = strip_margin(width);
            assert!(f32::from(margin.right) >= MARKS.x || f32::from(margin.top) >= MARKS.y, "{width}");
        }
    }
}
