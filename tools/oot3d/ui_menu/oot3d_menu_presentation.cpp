#include "oot3d_menu_presentation.h"

#include "oot3d_menu_art.h"
#include "oot3d_menu_draw.h"
#include "oot3d_menu_motion.h"
#include "oot3d_menu_font.h"
#include "oot3d_ui/ui_contract_types.h"

#include <algorithm>
#include <cmath>

namespace Oot3dNativeGame::Menu {
namespace {

using namespace Draw;

constexpr std::uint32_t kLayerShade = 0;
constexpr std::uint32_t kLayerPanel = 1;
constexpr std::uint32_t kLayerText = 2;
constexpr std::uint32_t kLayerCursor = 3;
// The list of values opens over whatever a narrow canvas leaves under it.
constexpr std::uint32_t kLayerListPanel = 10;
constexpr std::uint32_t kLayerListText = 11;
constexpr std::uint32_t kLayerListCursor = 12;
constexpr std::uint32_t kLayerModalBackdrop = 20;
constexpr std::uint32_t kLayerModalPanel = 21;
constexpr std::uint32_t kLayerModalText = 22;
constexpr std::uint32_t kLayerModalCursor = 23;

constexpr float kSlotAlpha = 0.53F;
constexpr float kSlotHoverAlpha = 0.66F;
constexpr float kSlotFocusAlpha = 0.80F;
constexpr float kSlotHelpAlpha = 0.65F;

struct Frame {
    float Dp = kDp;
    bool Touch = false;
    bool Compact = false;
    float CanvasWidth = 0.0F;
    float CanvasHeight = 0.0F;
    float Margin = 0.0F; // above and below the column, and right of a list
    float Left = 0.0F;
    float Width = 0.0F;
    float TabTop = 0.0F;
    float TabHeight = 0.0F;
    float BandDrop = 0.0F; // the paper below the tabs
    float RowHeight = 0.0F;
    float RowGap = 0.0F;
    float HelpSize = 0.0F;
    float HelpPadding = 0.0F;
    std::size_t HelpLines = 0; // at most
    float ButtonHeight = 0.0F;
    float ButtonGap = 0.0F;
    // Decided by the page's content.
    UiRect Rows;
    UiRect Help;
    float ButtonTop = 0.0F;
    std::size_t Visible = 0;
    [[nodiscard]] float Stride() const noexcept { return RowHeight + RowGap; }
    [[nodiscard]] float HelpLineHeight() const { return MeasureFont(FontStyle::Heading, HelpSize).LineHeight() * 1.12F; }
};

// Below this many dp of canvas height (a phone, a handheld, a small window)
// the column starts higher and its parts tighten so the rows keep room.
constexpr float kCompactHeightDp = 700.0F;
constexpr float kColumnDp = 720.0F;

Frame ComputeFrame(float canvasWidth, float canvasHeight, const Metrics& metrics) noexcept {
    Frame frame;
    const float dp = metrics.Dp;
    frame.Dp = dp;
    frame.Touch = metrics.Touch;
    frame.CanvasWidth = canvasWidth;
    frame.CanvasHeight = canvasHeight;
    frame.Compact = canvasHeight / dp < kCompactHeightDp;
    const bool compact = frame.Compact;
    const bool narrow = canvasWidth / dp < 1300.0F;
    frame.Margin = (compact ? 14.0F : 48.0F) * dp;
    frame.Left = (compact || narrow ? 28.0F : 82.5F) * dp;
    frame.Width = std::min(kColumnDp * dp, canvasWidth - 2.0F * frame.Left);
    frame.TabHeight = (compact ? 54.0F : 66.0F) * dp;
    frame.BandDrop = (compact ? 16.0F : 30.0F) * dp;
    // The paper hangs from the top edge.
    frame.TabTop = compact ? 0.0F : 26.0F * dp;
    // Touch targets of at least 44-48 dp, as the platforms recommend.
    frame.RowHeight = (compact && !metrics.Touch ? 44.0F : metrics.Touch ? 48.0F : 49.5F) * dp;
    frame.RowGap = (compact ? 6.0F : 9.0F) * dp;
    frame.HelpSize = (compact ? 16.0F : 18.5F) * dp;
    frame.HelpPadding = (compact ? 8.0F : 14.0F) * dp;
    frame.HelpLines = compact ? 2U : 5U;
    frame.ButtonHeight = (compact ? 46.0F : 58.0F) * dp;
    frame.ButtonGap = (compact ? 8.0F : 22.0F) * dp;
    return frame;
}

std::string HelpOf(const Row& row) {
    std::string help = row.Help;
    if (!row.Enabled && !row.UnavailableReason.empty()) help += (help.empty() ? "" : "\n") + row.UnavailableReason;
    return help;
}

// The page's rows, its help panel as tall as its longest text needs (the
// panel keeps its size while the focus moves), and the button below them.
void PlaceRows(const Model& model, Frame& frame) {
    const float dp = frame.Dp;
    const auto& tabs = model.Doc().Tabs;
    if (model.TabIndex() >= tabs.size()) return;
    const auto& rows = tabs[model.TabIndex()].Rows;
    const float top = frame.TabTop + frame.TabHeight + frame.BandDrop + (frame.Compact ? 8.0F : 16.5F) * dp;
    const float textWidth = frame.Width - 45.0F * dp;
    std::size_t lines = 1;
    for (const auto& row : rows) {
        const auto help = HelpOf(row);
        if (help.empty() || !row.Focusable()) continue;
        // A line breaks a little before its end; measuring once is enough.
        std::size_t needed = 0;
        for (std::size_t start = 0; start <= help.size();) {
            const auto end = std::min(help.find('\n', start), help.size());
            const float width = MeasureText(FontStyle::Heading, frame.HelpSize, std::string_view(help).substr(start, end - start));
            needed += static_cast<std::size_t>(std::max(1.0F, std::ceil(width / (textWidth * 0.95F))));
            start = end + 1;
        }
        lines = std::max(lines, needed);
    }
    lines = std::min(lines, frame.HelpLines);
    const float helpHeight = static_cast<float>(lines) * frame.HelpLineHeight() + 2.0F * frame.HelpPadding;
    const float helpGap = frame.Compact ? 8.0F * dp : 20.0F * dp;
    const float bottom = frame.CanvasHeight - frame.Margin - frame.ButtonHeight - frame.ButtonGap - helpHeight - helpGap;
    const float fits = std::floor((bottom - top + frame.RowGap) / frame.Stride());
    frame.Visible = static_cast<std::size_t>(std::max(1.0F, fits));
    const auto shown = static_cast<float>(std::clamp<std::size_t>(rows.size(), 1U, frame.Visible));
    frame.Rows = {frame.Left, top, frame.Width, shown * frame.Stride() - frame.RowGap};
    frame.Help = {frame.Left, frame.Rows.y + frame.Rows.height + helpGap, frame.Width, helpHeight};
    frame.ButtonTop = frame.Help.y + helpHeight + frame.ButtonGap;
}

Rect ToRect(const UiRect& rect) noexcept { return {rect.x, rect.y, rect.width, rect.height}; }

bool Hovered(const Model& model, HitKind kind, std::size_t index) noexcept {
    return model.Hover().Kind == kind && model.Hover().Index == index;
}

void DrawTabs(const Model& model, const Frame& frame, const Palette& palette, const Hints& hints, MenuMotion& motion,
              std::vector<UiPrimitive>& output, Layout& layout) {
    const float dp = frame.Dp;
    const auto& tabs = model.Doc().Tabs;
    const float size = (frame.Compact ? 18.0F : 21.0F) * dp;
    const float gap = 4.0F * dp;
    const float left = frame.Left + 3.0F * dp, right = frame.Left + frame.Width - 3.0F * dp;
    std::vector<float> widths;
    float letters = 0.0F;
    for (const auto& tab : tabs) {
        widths.push_back(MeasureText(FontStyle::Heading, size, tab.Title));
        letters += widths.back();
    }
    // The pages share the paper. When their titles need more, the strip
    // slides to keep the open page and the next one in view (a tap on it
    // moves on: touch has no shoulder buttons); a tab partly outside is left
    // out.
    const float count = static_cast<float>(std::max<std::size_t>(tabs.size(), 1U));
    const float room = right - left - gap * (count - 1.0F) - letters;
    const float padding = std::clamp(room / count, 32.0F * dp, 48.0F * dp);
    float total = 0.0F, selectedEnd = 0.0F;
    for (std::size_t index = 0; index < tabs.size(); ++index) {
        widths[index] += padding;
        total += (index != 0 ? gap : 0.0F) + widths[index];
        if (index == std::min(model.TabIndex() + 1, tabs.size() - 1)) selectedEnd = total;
    }
    const bool overflow = left + total > right + 0.5F * dp;
    float x = overflow ? left - std::max(0.0F, left + selectedEnd - right) : left;
    float end = left;
    // The torn paper from the picture's left edge to just past the column. Its
    // body is as tall as the tabs and what hangs below them.
    constexpr float kBody = 168.0F, kCurl = 340.0F; // texels
    const float bottom = frame.TabTop + frame.TabHeight, scale = (bottom + frame.BandDrop * 0.45F) / kBody;
    const UiRect band{0.0F, 0.0F, std::min(frame.CanvasWidth, frame.Left + frame.Width + 118.0F * dp), kPartBand.Height * scale};
    {
        const float end = kCurl * scale, body = band.width - end, piece = (kPartBand.Width - kCurl) * scale;
        for (float at = 0.0F; at < body; at += piece) {
            const float width = std::min(piece, body - at);
            // From the right, so that the last piece meets the curled end.
            Part(output, {kPartBand.X + kPartBand.Width - kCurl - width / scale, kPartBand.Y, width / scale, kPartBand.Height},
                 {body - at - width, 0.0F, width, band.height}, kLayerPanel);
        }
        Part(output, {kPartBand.X + kPartBand.Width - kCurl, kPartBand.Y, kCurl, kPartBand.Height}, {body, 0.0F, end, band.height}, kLayerPanel);
    }
    for (std::size_t index = 0; index < tabs.size(); x += widths[index] + gap, ++index) {
        const float width = widths[index];
        if (overflow && (x < left - 0.5F * dp || x + width > right + 0.5F * dp)) continue;
        const bool selected = index == model.TabIndex();
        const bool hovered = !selected && Hovered(model, HitKind::Tab, index);
        const UiRect rect{x, frame.TabTop, width, frame.TabHeight};
        if (selected) {
            motion.Glide(motion.TabX, x);
            motion.Glide(motion.TabWidth, width);
            Stretch([&](const MenuArtCell& piece, const UiRect& at) { Part(output, piece, at, kLayerPanel); }, kPartTab, 20.0F,
                    {motion.TabX, 0.0F, motion.TabWidth, bottom + frame.BandDrop * 0.30F}, dp / kPageTexelsPerDp);
        }
        const float letterSize = selected ? size * 1.06F : size;
        AppendText(output, Lettering(letterSize, selected || hovered ? palette.Text : MenuColor(0xF0E4CA), palette, TextAlign::Center, kLayerText),
                   rect.x + rect.width * 0.5F, CenteredBaseline(letterSize, rect.y, rect.height), tabs[index].Title);
        layout.Regions.push_back({ToRect(rect), HitKind::Tab, index});
        end = x + width;
    }
    // The keys that turn the pages, at both ends (none on touch).
    const float hintSize = 17.0F * dp;
    const float baseline = CenteredBaseline(hintSize, frame.TabTop, frame.TabHeight);
    const float hintGap = 12.0F * dp;
    if (!hints.TabPrevious.empty() && frame.Left - hintGap - MeasureText(FontStyle::Heading, hintSize, hints.TabPrevious) > 0.0F)
        AppendText(output, Lettering(hintSize, palette.Text, palette, TextAlign::Right, kLayerText), frame.Left - hintGap,
                   baseline, hints.TabPrevious);
    if (!hints.TabNext.empty()) {
        const float at = std::max(end, frame.Left + frame.Width) + hintGap;
        if (at + MeasureText(FontStyle::Heading, hintSize, hints.TabNext) < frame.CanvasWidth)
            AppendText(output, Lettering(hintSize, palette.Text, palette, TextAlign::Left, kLayerText), at, baseline, hints.TabNext);
    }
}

void DrawRows(const Model& model, const Frame& frame, const Palette& palette, MenuMotion& motion, std::vector<UiPrimitive>& output,
              Layout& layout) {
    const float dp = frame.Dp;
    const auto& tabs = model.Doc().Tabs;
    if (model.TabIndex() >= tabs.size()) return;
    const auto& rows = tabs[model.TabIndex()].Rows;
    // A finger drags the rows by this stride.
    layout.RowsArea = ToRect(frame.Rows);
    layout.RowStride = frame.Stride();
    const std::size_t first = model.ScrollOffset();
    const std::size_t last = std::min(rows.size(), first + frame.Visible);
    const float size = (frame.Compact ? 19.0F : 22.0F) * dp;
    const float inset = 22.5F * dp;
    const float gap = 14.0F * dp;
    float y = frame.Rows.y;
    for (std::size_t index = first; index < last; ++index, y += frame.Stride()) {
        const auto& row = rows[index];
        const UiRect rect{frame.Rows.x, y, frame.Rows.width, frame.RowHeight};
        const float baseline = CenteredBaseline(size, rect.y, rect.height);
        const float right = rect.x + rect.width - inset;
        if (row.Kind == RowKind::Heading) {
            // Not as the last line shown, apart from its rows.
            if (index + 1U == last && last < rows.size()) continue;
            AppendText(output, Lettering(size, palette.Heading, palette, TextAlign::Left, kLayerText), rect.x + 6.0F * dp,
                       baseline + 5.0F * dp, row.Key);
            continue;
        }
        if (row.Kind == RowKind::Info) {
            // Read only: no line around it, as nothing here can be pressed.
            Quad(output, rect, WithAlpha(palette.Slot, 0.34F), kLayerPanel);
            const std::string text = ElideText(FontStyle::Heading, size, row.Text, rect.width * 0.62F);
            const float textWidth = AppendText(output, Lettering(size, palette.Text, palette, TextAlign::Right, kLayerText),
                                               right, baseline, text);
            AppendText(output, Lettering(size, palette.Help, palette, TextAlign::Left, kLayerText), rect.x + inset, baseline,
                       ElideText(FontStyle::Heading, size, row.Key, rect.width - 2.0F * inset - textWidth - gap));
            continue;
        }
        const bool focused = index == model.RowIndex();
        const bool cursor = focused && model.FocusPane() == Pane::Rows;
        const bool hovered = !focused && Hovered(model, HitKind::Row, index);
        const UiColor ink = row.Enabled ? palette.Text : palette.Disabled;
        Slot(output, rect, dp, palette, focused ? kSlotFocusAlpha : hovered ? kSlotHoverAlpha : kSlotAlpha, kLayerPanel);
        float valueLeft = right;
        if (row.Kind == RowKind::Action) {
            const float width = 12.0F * dp, height = 18.5F * dp;
            Part(output, kPartArrowRight, {right - width, rect.y + (rect.height - height) * 0.5F, width, height}, kLayerText,
                {1.0F, 1.0F, 1.0F, row.Enabled ? focused ? 1.0F : 0.7F : 0.35F});
            valueLeft -= width;
        } else {
            // Values share a centre; a long one takes room from the left.
            const float arrowWidth = 16.5F * dp, arrowHeight = 25.5F * dp, side = arrowWidth + 12.0F * dp;
            const float keyWidth = std::min(MeasureText(FontStyle::Heading, size, row.Key), rect.width * 0.45F);
            const float widest = rect.width - 2.0F * inset - keyWidth - gap - 2.0F * side;
            const std::string value = ElideText(FontStyle::Heading, size, row.ValueText(), std::max(40.0F * dp, widest));
            const float valueWidth = MeasureText(FontStyle::Heading, size, value);
            const float zone = std::max(224.0F * dp, valueWidth + 2.0F * side);
            const float centre = right - zone * 0.5F;
            valueLeft = right - (zone > 224.5F * dp ? zone : (zone + valueWidth) * 0.5F);
            AppendText(output,
                       Lettering(size, focused && row.Enabled ? palette.Chosen : ink, palette, TextAlign::Center, kLayerText),
                       centre, baseline, value);
            // A dot before a value that is not the default one.
            if (row.IsModified && !cursor)
                AppendText(output, Lettering(size * 0.8F, palette.Heading, palette, TextAlign::Right, kLayerText),
                           centre - valueWidth * 0.5F - 7.0F * dp, baseline - 1.0F * dp, "\xE2\x80\xA2");
            if (cursor && row.Enabled) {
                // The arrows are buttons for the pointer: they step, and
                // repeat while held. They come before the row they lie on.
                valueLeft = right - zone;
                const auto arrow = [&](float at, const MenuArtCell& cell, HitKind kind) {
                    const float grow = Hovered(model, kind, 0) ? 1.15F : 1.0F;
                    const float width = arrowWidth * grow, height = arrowHeight * grow;
                    Part(output, cell, {at - width * 0.5F, rect.y + (rect.height - height) * 0.5F, width, height}, kLayerText);
                    layout.Regions.push_back({{at - 24.0F * dp, rect.y, 48.0F * dp, rect.height}, kind, 0});
                };
                arrow(right - zone + arrowWidth * 0.5F, kPartArrowLeft, HitKind::NumberDown);
                arrow(right - arrowWidth * 0.5F, kPartArrowRight, HitKind::NumberUp);
            }
        }
        layout.Regions.push_back({ToRect(rect), HitKind::Row, index});
        AppendText(output, Lettering(size, ink, palette, TextAlign::Left, kLayerText), rect.x + inset, baseline,
                   ElideText(FontStyle::Heading, size, row.Key, valueLeft - gap - rect.x - inset));
        if (focused) {
            motion.Glide(motion.CursorY, rect.y, motion.Turned <= 0.0F);
            Cursor(output, {rect.x, motion.CursorY, rect.width, rect.height}, dp, kLayerCursor, cursor ? 1.0F : 0.5F, 0.6F);
        }
    }
    // Where the shown rows lie among all of them, beside the column.
    if (rows.size() > frame.Visible) {
        const UiRect track{frame.Left - 18.0F * dp, frame.Rows.y, 5.0F * dp, frame.Rows.height};
        Quad(output, track, WithAlpha(palette.Slot, 0.7F), kLayerPanel);
        const float thumb = std::max(18.0F * dp, track.height * static_cast<float>(frame.Visible) / static_cast<float>(rows.size()));
        const float travel = track.height - thumb;
        const float at = track.y + travel * static_cast<float>(first) / static_cast<float>(rows.size() - frame.Visible);
        Quad(output, {track.x + 1.0F * dp, at, track.width - 2.0F * dp, thumb}, palette.Heading, kLayerPanel);
    }
}

// The open list of values: slots like the rows', beside the row they are for.
void DrawChoices(const Model& model, const Frame& frame, const Palette& palette, MenuMotion& motion, std::vector<UiPrimitive>& output,
                 Layout& layout) {
    const auto* row = model.FocusedRow();
    const bool shows = row != nullptr && row->Kind == RowKind::Choice && model.FocusPane() == Pane::Choices;
    motion.List = shows ? motion.Toward(motion.List, 0.16F) : 0.0F;
    if (!shows) return;
    const auto from = output.size();
    const float dp = frame.Dp;
    const float size = (frame.Compact ? 18.0F : 20.0F) * dp;
    const float inset = 20.0F * dp;
    const float height = (frame.Touch ? 44.0F : 42.0F) * dp;
    const float stride = height + 6.0F * dp;
    float width = 200.0F * dp;
    for (const auto& choice : row->Choices)
        width = std::max(width, MeasureText(FontStyle::Heading, size, choice) + 2.0F * inset);
    const float edge = frame.CanvasWidth - 20.0F * dp;
    width = std::min({width, 420.0F * dp, frame.CanvasWidth - 40.0F * dp});
    const float x = std::min(frame.Left + frame.Width + 26.0F * dp, edge - width);
    const bool over = x < frame.Left + frame.Width + 10.0F * dp;
    const std::size_t count = row->Choices.size();
    const float room = frame.CanvasHeight - 2.0F * frame.Margin;
    const auto fit = static_cast<std::size_t>(std::max(1.0F, std::floor((room + 6.0F * dp) / stride)));
    const std::size_t shown = std::min(count, fit);
    // Keep the cursor visible when the list is long.
    const std::size_t at = model.ChoiceIndex();
    const std::size_t first = at >= shown ? std::min(at + 1U - shown, count - shown) : 0U;
    const float total = static_cast<float>(shown) * stride - 6.0F * dp;
    const std::size_t line = model.RowIndex() - std::min(model.RowIndex(), model.ScrollOffset());
    const float rowCentre = frame.Rows.y + static_cast<float>(line) * frame.Stride() + frame.RowHeight * 0.5F;
    float y = std::clamp(rowCentre - total * 0.5F, frame.Margin, std::max(frame.Margin, frame.CanvasHeight - frame.Margin - total));
    if (count > shown) {
        layout.ChoicesArea = {x, y, width, static_cast<float>(shown) * stride};
        layout.ChoiceStride = stride;
    }
    std::vector<HitRegion> regions;
    for (std::size_t index = first; index < first + shown; ++index, y += stride) {
        const UiRect rect{x, y, width, height};
        const bool current = static_cast<int>(index) == row->Value;
        const bool available = !row->ChoiceAvailable || row->ChoiceAvailable(static_cast<int>(index));
        const bool focused = index == at;
        Slot(output, rect, dp, palette, over ? 0.95F : focused ? kSlotFocusAlpha : kSlotHoverAlpha, kLayerListPanel);
        AppendText(output,
                   Lettering(size, !available ? palette.Disabled : current ? palette.Chosen : palette.Text, palette,
                             TextAlign::Left, kLayerListText),
                   rect.x + inset, CenteredBaseline(size, rect.y, rect.height),
                   ElideText(FontStyle::Heading, size, row->Choices[index], width - 2.0F * inset));
        if (focused) {
            motion.Glide(motion.ListY, rect.y, motion.ListFresh);
            Cursor(output, {rect.x, motion.ListY, rect.width, rect.height}, dp, kLayerListCursor, 1.0F, 0.6F);
        }
        regions.push_back({ToRect(rect), HitKind::Choice, index});
    }
    const float come = Settle(motion.List);
    MoveDrawing(output, from, {.Alpha = come, .X = (come - 1.0F) * 22.0F * dp});
    // The list lies over the rows on a narrow canvas: its targets go first.
    layout.Regions.insert(layout.Regions.begin(), regions.begin(), regions.end());
}

void DrawHelp(const Model& model, const Frame& frame, const Palette& palette, std::vector<UiPrimitive>& output) {
    const auto* row = model.FocusedRow();
    if (row == nullptr) return;
    const float dp = frame.Dp;
    const float inset = 22.5F * dp;
    Slot(output, frame.Help, dp, palette, kSlotHelpAlpha, kLayerPanel);
    const float lineHeight = frame.HelpLineHeight();
    const auto metrics = MeasureFont(FontStyle::Heading, frame.HelpSize);
    const float textWidth = frame.Help.width - 2.0F * inset;
    const auto fits = static_cast<std::size_t>(std::max(1.0F, std::round((frame.Help.height - 2.0F * frame.HelpPadding) / lineHeight)));
    auto lines = WrapText(FontStyle::Heading, frame.HelpSize, HelpOf(*row), textWidth);
    if (lines.size() > fits) {
        lines.resize(fits);
        lines.back() = ElideText(FontStyle::Heading, frame.HelpSize, lines.back() + " \xE2\x80\xA6", textWidth);
    }
    float y = frame.Help.y + frame.HelpPadding;
    for (const auto& line : lines) {
        AppendText(output, Lettering(frame.HelpSize, palette.Help, palette, TextAlign::Left, kLayerText), frame.Help.x + inset,
                   y + metrics.Ascent, line);
        y += lineHeight;
    }
}

// Resume, on every page, then the last change's outcome and the controls.
void DrawFooter(const Model& model, const Frame& frame, const Palette& palette, const Hints& hints,
                std::vector<UiPrimitive>& output, Layout& layout) {
    const float dp = frame.Dp;
    const float labelSize = (frame.Compact ? 19.0F : 22.5F) * dp;
    const UiRect button{frame.Left, frame.ButtonTop, 172.5F * dp * (frame.Compact ? 0.85F : 1.0F), frame.ButtonHeight};
    const bool hovered = model.Hover().Kind == HitKind::Close;
    Button(output, button, kResumeLabel, labelSize, palette, hovered, kLayerPanel, kLayerText, kLayerCursor);
    layout.Regions.push_back({ToRect(button), HitKind::Close, 0});
    const float left = button.x + button.width + 20.0F * dp;
    const float right = frame.Left + frame.Width;
    const float size = 17.0F * dp;
    const bool status = !model.Status().empty();
    // Two lines beside the button where it is tall enough, else one: the
    // outcome takes the place of the controls.
    const bool both = !frame.Compact;
    const float half = button.height * 0.5F;
    if (status) {
        AppendText(output,
                   Lettering(size, model.StatusIsError() ? palette.Error : palette.Success, palette, TextAlign::Left, kLayerText),
                   left, CenteredBaseline(size, button.y, both ? half : button.height),
                   ElideText(FontStyle::Heading, size, model.Status(), right - left));
        if (!both) return;
    }
    const float baseline = CenteredBaseline(size, button.y + (both && status ? half : 0.0F),
                                            both && status ? half : button.height);
    float x = left;
    // A control the device lacks is left out, and so is one without room.
    bool full = false;
    const auto hint = [&](const std::string& control, const char* label) {
        if (control.empty() || full) return;
        const float width = MeasureText(FontStyle::Heading, size, control) + 6.0F * dp + MeasureText(FontStyle::Body, size, label);
        if (x + width > right) {
            full = true;
            return;
        }
        x += AppendText(output, Lettering(size, palette.Text, palette, TextAlign::Left, kLayerText), x, baseline, control) +
             6.0F * dp;
        x += AppendText(output, Lettering(size, palette.Help, palette, TextAlign::Left, kLayerText, FontStyle::Body), x,
                        baseline, label) + 18.0F * dp;
    };
    const bool choices = model.FocusPane() == Pane::Choices;
    const bool modal = model.FocusPane() == Pane::Modal;
    hint(hints.Confirm, modal ? "Choose" : "Select");
    const auto* row = model.FocusedRow();
    if (!modal && !choices && row != nullptr && row->Kind != RowKind::Action) hint(hints.Change, "Change");
    if (modal || choices) hint(hints.Back, modal ? "Cancel" : "Back");
    else hint(hints.Close, kResumeLabel);
}

// The question, or the card shown without the menu, in the canvas's middle.
void DrawModal(const Model& model, const Frame& frame, const Palette& palette, std::vector<UiPrimitive>& output,
               Layout& layout) {
    const auto& modal = model.CurrentModal();
    if (!modal.has_value()) return;
    const float dp = frame.Dp;
    Quad(output, {0.0F, 0.0F, frame.CanvasWidth, frame.CanvasHeight}, palette.Backdrop, kLayerModalBackdrop);
    const float padding = 28.0F * dp;
    const float width = std::min(std::max(240.0F, modal->WidthDp) * dp, frame.CanvasWidth - 2.0F * padding);
    const float titleSize = 25.0F * dp;
    const float lineSize = (frame.Compact ? 16.0F : 18.5F) * dp;
    const auto metrics = MeasureFont(FontStyle::Heading, lineSize);
    const float lineHeight = metrics.LineHeight() * 1.12F;
    std::vector<std::string> lines;
    for (const auto& text : modal->Lines)
        for (auto& line : WrapText(FontStyle::Heading, lineSize, text, width - 2.0F * padding)) lines.push_back(std::move(line));
    const float titleHeight = 40.0F * dp;
    const float textHeight = static_cast<float>(lines.size()) * lineHeight;
    const float buttonHeight = (frame.Compact ? 48.0F : 58.0F) * dp;
    const float height = padding * 0.75F + titleHeight + 6.0F * dp + textHeight + 20.0F * dp + buttonHeight + padding;
    const UiRect box{(frame.CanvasWidth - width) * 0.5F, std::max(0.0F, (frame.CanvasHeight - height) * 0.5F), width, height};
    Slot(output, box, dp, palette, 0.88F, kLayerModalPanel);
    float y = box.y + padding * 0.75F;
    AppendText(output, Lettering(titleSize, palette.Text, palette, TextAlign::Left, kLayerModalText), box.x + padding,
               CenteredBaseline(titleSize, y, titleHeight),
               ElideText(FontStyle::Heading, titleSize, modal->Title, width - 2.0F * padding));
    y += titleHeight + 6.0F * dp;
    for (const auto& line : lines) {
        AppendText(output, Lettering(lineSize, palette.Help, palette, TextAlign::Left, kLayerModalText), box.x + padding,
                   y + metrics.Ascent, line);
        y += lineHeight;
    }
    y += 20.0F * dp;
    const float gap = 20.0F * dp;
    const float buttonWidth = std::min(230.0F * dp, (width - 2.0F * padding - gap) * 0.5F);
    const auto button = [&](float x, const std::string& label, bool highlighted, HitKind kind) {
        const UiRect rect{x, y, buttonWidth, buttonHeight};
        float size = 21.0F * dp;
        const float wide = MeasureText(FontStyle::Heading, size, label), most = buttonWidth - 36.0F * dp;
        if (wide > most) size *= std::max(0.6F, most / wide);
        Button(output, rect, label, size, palette, highlighted, kLayerModalPanel, kLayerModalText, kLayerModalCursor);
        layout.Regions.push_back({ToRect(rect), kind, 0});
    };
    const float middle = box.x + width * 0.5F;
    if (modal->SingleButton()) {
        button(middle - buttonWidth * 0.5F, modal->ConfirmLabel, true, HitKind::ModalConfirm);
        return;
    }
    button(middle - gap * 0.5F - buttonWidth, modal->ConfirmLabel, model.ModalConfirmHighlighted(),
           HitKind::ModalConfirm);
    button(middle + gap * 0.5F, modal->CancelLabel, !model.ModalConfirmHighlighted(), HitKind::ModalCancel);
}

} // namespace

void MenuMotion::Glide(float& value, float target, bool jump) const noexcept {
    value = Instant || jump || value < 0.0F ? target : GlideTo(value, target, Seconds, 0.040F);
}

float MenuDensityScale(float heightMillimetres) noexcept {
    // 1080 dp at 0.15 mm each: a picture shorter than 162 mm (a phone, a
    // handheld, a small tablet) scales up, at most to a 2.6x (a phone's
    // 62 mm landscape height); taller ones (laptops, monitors) keep 1.
    constexpr float kMillimetresPerDp = 0.15F;
    if (!std::isfinite(heightMillimetres) || heightMillimetres < 20.0F || heightMillimetres > 2000.0F) return 1.0F;
    return std::clamp(1080.0F * kMillimetresPerDp / heightMillimetres, 1.0F, 2.6F);
}

UiRect MenuColumn(float canvasWidth, float canvasHeight, const Metrics& metrics) noexcept {
    const Frame frame = ComputeFrame(canvasWidth, canvasHeight, metrics);
    return {0.0F, 0.0F, std::min(canvasWidth, frame.Left + frame.Width), canvasHeight};
}

std::size_t AppendMenuPresentation(Model& model, float canvasWidth, float canvasHeight,
                                   std::vector<UiPrimitive>& output, const Palette& palette, const Hints& hints,
                                   const Metrics& metrics, MenuMotion* moving) {
    const auto before = output.size();
    MenuMotion still;
    MenuMotion& motion = moving != nullptr ? *moving : still;
    if (!model.IsOpen()) return 0;
    motion.Shown = motion.Toward(motion.Shown, 0.20F);
    motion.Turned = motion.Toward(motion.Turned, 0.20F);
    motion.ListFresh = motion.List <= 0.0F;
    if (motion.Tab != model.TabIndex()) {
        motion.From = motion.Tab < model.TabIndex() ? 1.0F : -1.0F;
        motion.Turned = motion.Instant ? 1.0F : 0.0F;
        motion.Tab = model.TabIndex();
    }
    motion.Question = model.CurrentModal().has_value() ? motion.Toward(motion.Question, 0.16F) : 0.0F;
    const float open = Settle(motion.Shown), turned = Settle(motion.Turned);
    Frame frame = ComputeFrame(canvasWidth, canvasHeight, metrics);
    // The modal's buttons go first: they are the only targets while it is up.
    Layout layout;
    DrawModal(model, frame, palette, output, layout);
    MoveDrawing(output, before, {.Alpha = Settle(motion.Question)});
    if (!model.CardOnly()) {
        PlaceRows(model, frame);
        model.SetVisibleRows(frame.Visible);
        Layout page;
        // The game darkens towards the column and stays clear at the right.
        Art(output, kShadeCell, {0.0F, 0.0F, std::min(canvasWidth, (frame.Left + frame.Width) * 1.18F), canvasHeight},
            kLayerShade, palette.Shade);
        MoveDrawing(output, output.size() - 1U, {.Alpha = open});
        const float dp = frame.Dp;
        auto from = output.size();
        DrawTabs(model, frame, palette, hints, motion, output, page);
        MoveDrawing(output, from, {.Alpha = open, .Y = (open - 1.0F) * 60.0F * dp});
        from = output.size();
        DrawRows(model, frame, palette, motion, output, page);
        DrawHelp(model, frame, palette, output);
        MoveDrawing(output, from, {.Alpha = turned, .X = (1.0F - turned) * motion.From * 30.0F * dp});
        DrawFooter(model, frame, palette, hints, output, page);
        DrawChoices(model, frame, palette, motion, output, page);
        MoveDrawing(output, from, {.Alpha = open, .X = (open - 1.0F) * 46.0F * dp});
        layout.Regions.insert(layout.Regions.end(), page.Regions.begin(), page.Regions.end());
        if (!model.CurrentModal().has_value()) {
            layout.RowsArea = page.RowsArea;
            layout.RowStride = page.RowStride;
            layout.ChoicesArea = page.ChoicesArea;
            layout.ChoiceStride = page.ChoiceStride;
        }
    }
    model.SetLayout(std::move(layout));
    return output.size() - before;
}

} // namespace Oot3dNativeGame::Menu
