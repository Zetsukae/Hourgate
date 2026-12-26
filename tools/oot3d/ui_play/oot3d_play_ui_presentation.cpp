#include "oot3d_play_ui.h"

#include "oot3d_menu_draw.h"
#include "oot3d_menu_motion.h"
#include "oot3d_ui/ui_pause_atlas_regions.h"

#include <algorithm>
#include <cmath>
#include <span>

namespace Oot3dNativeGame::Play {
namespace {

using namespace Menu;
using namespace Menu::Draw;

enum Layer : std::uint32_t { kShade, kPanel, kFill, kPicture, kLetters, kCorners };

constexpr UiColor kOtherAge = MenuColor(0x5A534C, 0.85F);
constexpr UiColor kOtherAgeModel = MenuColor(0x9A938C);
constexpr UiColor kFull = MenuColor(0x7CF25A);

struct Canvas {
  std::vector<UiPrimitive> &Out;
  const Look &Pictures;
  Palette Colors{};
  float Dp, Left, Top, Width, Height;

  Canvas(std::vector<UiPrimitive> &out, const Look &look, float width, float height)
      : Out(out), Pictures(look), Dp(std::min(height / 1080.0F, width / 1920.0F)), Left((width - 1920.0F * Dp) * 0.5F),
        Top((height - 1080.0F * Dp) * 0.5F), Width(width), Height(height) {}

  [[nodiscard]] UiRect At(float x, float y, float width, float height) const {
    return {Left + x * Dp, Top + y * Dp, width * Dp, height * Dp};
  }
  float Text(float x, float baseline, float size, std::string_view text, TextAlign align = TextAlign::Left,
             UiColor color = MenuColor(0xF7F0DF), FontStyle font = FontStyle::Heading) const {
    return AppendText(Out, Lettering(size * Dp, color, Colors, align, kLetters, font), Left + x * Dp, Top + baseline * Dp, text) / Dp;
  }
  void Panel(float x, float y, float width, float height, float alpha = 0.62F) const {
    Slot(Out, At(x, y, width, height), Dp, Colors, alpha, kPanel);
  }
  void Line(float x, float y, float width, float height) const {
    Quad(Out, At(x, y, width, height), Colors.SlotLine, kFill);
  }
  void Picture(const oot3d::ui::UiTextureIdentity &sheet, const UiRect &uv, const UiRect &place, UiColor color = {1, 1, 1, 1}) const {
    UiPrimitive primitive;
    primitive.subsystem = oot3d::ui::UiSubsystem::GameplayHud;
    primitive.role = oot3d::ui::UiPrimitiveRole::PauseBackground;
    primitive.texture = sheet;
    primitive.destination = place;
    primitive.uv = uv;
    primitive.color = color;
    primitive.layer = kPicture;
    Out.push_back(std::move(primitive));
  }
  // An item's picture `size` large round (x, y); `turned` stands the swords,
  // which lie slanted on the sheet, upright.
  void ItemPicture(std::uint8_t item, float x, float y, float size, UiColor color = {1, 1, 1, 1}, bool turned = false) const {
    UiRect uv;
    if (Pictures.IconPlace) {
      const auto place = Pictures.IconPlace(item);
      if (!place) return;
      uv = {(*place)[0], (*place)[1], (*place)[2], (*place)[3]};
    } else {
      const auto *region = oot3d::ui::Oot3dItemIconAtlasRegion(static_cast<oot3d::ui::ItemId>(item));
      if (region == nullptr) return;
      uv = {static_cast<float>(region->rect.x) / oot3d::ui::kOot3dItemIconAtlasWidth,
            static_cast<float>(region->rect.y) / oot3d::ui::kOot3dItemIconAtlasHeight,
            static_cast<float>(region->rect.width) / oot3d::ui::kOot3dItemIconAtlasWidth,
            static_cast<float>(region->rect.height) / oot3d::ui::kOot3dItemIconAtlasHeight};
    }
    // The sheet is square, so its uv has the picture's proportions.
    const float scale = size / std::max(uv.width, uv.height), half = uv.width * scale * 0.5F, tall = uv.height * scale * 0.5F;
    const auto draw = [&](float shift, UiColor tint, bool shadow) {
      const auto place = At(x - half + shift, y - tall + shift, 2 * half, 2 * tall);
      Picture(Pictures.ItemIcons, uv, place, tint);
      auto &primitive = Out.back();
      primitive.texture_alpha_only = shadow;
      if (shadow) primitive.layer = kFill;
      if (!turned) return;
      constexpr float kEighth = 0.70710678F;
      const float cx = place.x + place.width * 0.5F, cy = place.y + place.height * 0.5F;
      std::array<oot3d::ui::UiVertex, 4> corners{};
      for (std::size_t corner = 0; corner < 4U; ++corner) {
        const float right = corner % 2U == 0U ? 0.0F : 1.0F, down = corner < 2U ? 0.0F : 1.0F;
        const float dx = (right - 0.5F) * place.width, dy = (down - 0.5F) * place.height;
        corners[corner] = {cx + (dx + dy) * kEighth, cy + (dy - dx) * kEighth, uv.x + right * uv.width, uv.y + down * uv.height};
      }
      const float reach = place.width * kEighth;
      primitive.destination = {cx - reach, cy - reach, 2 * reach, 2 * reach};
      primitive.corners = corners;
    };
    draw(5, MenuColor(0x000000, 0.45F * color.alpha), true);
    draw(0, color, false);
  }
  void Hints(std::initializer_list<std::pair<Control, const char *>> hints, float right, float baseline) const {
    std::string line;
    for (const auto &[control, label] : hints) {
      const auto &prompt = Pictures.Prompts[static_cast<std::size_t>(control)];
      if (prompt.empty()) continue;
      line += (line.empty() ? "" : "      ") + std::string(label) + "  " + prompt;
    }
    Text(right, baseline, 29, line, TextAlign::Right, Colors.Help);
  }
  // A name, a fine line and the words under it, centred on `x`.
  void Words(float x, float top, float width, const std::string &name, const std::string &description) const {
    if (name.empty()) return;
    // A long name stands smaller before anything of it is left out.
    const float size = std::clamp(54 * width / std::max(1.0F, MeasureText(FontStyle::Heading, 54, name)), 34.0F, 54.0F);
    Text(x, top + 42, size, ElideText(FontStyle::Heading, size, name, width + 1), TextAlign::Center);
    Rule(Out, Left + x * Dp, Top + (top + 66) * Dp, 230 * Dp, Dp, kPicture);
    float y = top + 118;
    std::size_t start = 0;
    while (start <= description.size()) {
      const auto end = std::min(description.find('\n', start), description.size());
      for (const auto &line : WrapText(FontStyle::Body, 31, std::string_view(description).substr(start, end - start), width)) {
        Text(x, y, 31, line, TextAlign::Center, Colors.Help, FontStyle::Body);
        y += 40;
      }
      start = end + 1;
    }
  }
  void Number(const Cell &cell, float right, float baseline, float size) const {
    if (cell.Owned && cell.Count >= 0)
      Text(right, baseline, size, std::to_string(cell.Count) + cell.Of, TextAlign::Right,
           !cell.Usable ? Colors.Disabled : cell.Full ? kFull : Colors.Text);
  }
  [[nodiscard]] UiColor Tint(const Cell &cell) const { return cell.Usable ? MenuColor(cell.Color) : kOtherAge; }
  // A slot over the game: of the item bar, the gear bar.
  void Place(const Cell &cell, bool selected, bool gold) const {
    const auto rect = At(cell.X, cell.Y, cell.Width, cell.Height);
    SquareSlot(Out, rect, Dp, gold, kPanel);
    if (cell.Owned) ItemPicture(cell.Item, cell.X + cell.Width * 0.5F, cell.Y + cell.Height * 0.5F, std::min(cell.Width, cell.Height) * 1.04F, Tint(cell));
    Number(cell, cell.X + cell.Width - 6, cell.Y + cell.Height - 7, 34);
    if (selected) Cursor(Out, rect, Dp, kCorners);
  }
  // A slot painted on a page of the pause menu.
  void PaintedPlace(const Cell &cell, const PageSlot &slot) const {
    if (!cell.Equipped || !cell.Owned || !(slot.Gold.Width > 0)) return;
    const float out = kGoldMargin / kPageTexelsPerDp;
    Sheet(Out, kGoldSheet, kGoldSheetWidth, kGoldSheetHeight, slot.Gold,
          At(slot.X - out, slot.Y - out, slot.Gold.Width / kPageTexelsPerDp, slot.Gold.Height / kPageTexelsPerDp), kPanel);
  }
  // The frame of `slot`, on its way there from another.
  void PaintedCursor(const PageSlot &slot, const std::array<float, 4> &at) const {
    const float out = kRingMargin / kPageTexelsPerDp;
    Sheet(Out, kRingSheet, kRingSheetWidth, kRingSheetHeight, slot.Ring,
          At(at[0] - out, at[1] - out, at[2] + 2.0F * out, at[3] + 2.0F * out), kCorners);
  }
  // Moves and fades what was drawn since `from`; in dp.
  void Move(std::size_t from, float alpha, float x = 0.0F, float y = 0.0F, float scale = 1.0F, float centreX = 960.0F, float centreY = 540.0F) const {
    MoveDrawing(Out, from, {alpha, x * Dp, y * Dp, scale, Left + centreX * Dp, Top + centreY * Dp});
  }
};

constexpr std::array<const char *, static_cast<std::size_t>(Tab::Count)> kTabNames{"Collection", "Equipment", "Items", "System"};

const char *CommandName(Command command) {
  switch (command) {
  case Command::Save: return "Save";
  case Command::LoadState: return "Load last save state";
  case Command::Map: return "Map";
  case Command::SaveState: return "Make a save state";
  case Command::Notebook: return "Bombers' Notebook";
  case Command::Settings: return "Settings";
  case Command::Quit: return "Quit game";
  default: return "";
  }
}

constexpr float kFirstTab = 560, kTabStride = 228; // clear of twenty hearts

// A picture made for 1920 x 1080 dp, turned over at its edges to fill a wider
// or a taller window.
void DrawWhole(const Canvas &canvas, std::string_view picture, std::uint32_t layer) {
  const auto draw = [&](const MenuArtCell &cell, const UiRect &place) { Sheet(canvas.Out, picture, 1, 1, cell, place, layer); };
  const auto middle = canvas.At(0, 0, 1920, 1080);
  draw({0, 0, 1, 1}, middle);
  const float side = canvas.Left / middle.width, above = canvas.Top / middle.height;
  draw({side, 0, -side, 1}, {0, middle.y, canvas.Left, middle.height});
  draw({1, 0, -side, 1}, {middle.x + middle.width, middle.y, canvas.Left, middle.height});
  draw({0, above, 1, -above}, {middle.x, 0, middle.width, canvas.Top});
  draw({0, 1, 1, -above}, {middle.x, middle.y + middle.height, middle.width, canvas.Top});
}

void DrawHeader(const Canvas &canvas, Tab current, float open, const Snapshot &state) {
  const auto draw = [&](const MenuArtCell &cell, const UiRect &place) { Sheet(canvas.Out, kHeaderPicture, 1, 1, cell, place, kFill); };
  const auto band = canvas.At(0, 0, 1920, kHeaderHeight);
  draw({0, 0, 1, 1}, band);
  const float side = canvas.Left / band.width;
  // Plain paper beyond the curls of the corners.
  constexpr float kTorn = 178.0F * 0.75F / kHeaderHeight, kFrom = 0.25F;
  draw({kFrom + side, 0, -side, kTorn}, {0, band.y, canvas.Left, band.height * kTorn});
  draw({kFrom, 0, side, kTorn}, {band.x + band.width, band.y, canvas.Left, band.height * kTorn});
  draw({0, 0.01F, 1, 0.02F}, {0, 0, canvas.Width, canvas.Top});

  const auto tab = canvas.At(kFirstTab + kTabStride * open, 0, 220, 113);
  Part(canvas.Out, kPartTab, {tab.x, 0, tab.width, tab.y + tab.height}, kPicture);
  for (std::size_t index = 0; index < kTabNames.size(); ++index)
    canvas.Text(kFirstTab + kTabStride * static_cast<float>(index) + 110, 72, 36, state.Game != nullptr ? state.Game->PageOf(static_cast<Tab>(index)).Name : kTabNames[index],
                TextAlign::Center, index == static_cast<std::size_t>(current) ? canvas.Colors.Text : MenuColor(0xF0E4CA));
  canvas.Text(kFirstTab - 8, 71, 30, canvas.Pictures.Prompts[static_cast<std::size_t>(Control::TabPrevious)], TextAlign::Right);
  canvas.Text(kFirstTab + kTabStride * 4 + 2, 71, 30, canvas.Pictures.Prompts[static_cast<std::size_t>(Control::TabNext)]);
  // The rupees and what the wallet holds.
  const int most = WalletRoom(state);
  const std::string held = std::to_string(state.Rupees), room = "/" + std::to_string(most);
  const float roomWidth = MeasureText(FontStyle::Heading, 30, room);
  canvas.Text(1838, 74, 30, room, TextAlign::Right, canvas.Colors.Help);
  canvas.Text(1834 - roomWidth, 74, 44, held, TextAlign::Right, state.Rupees >= most ? kFull : canvas.Colors.Text);
  if (state.Game == nullptr) return; // the game's own stand there
  Part(canvas.Out, kPartRupee, canvas.At(1822 - roomWidth - MeasureText(FontStyle::Heading, 44, held) - 32, 35, 30, 49), kPicture);
  // Two rows of ten hearts, the last one as far as it is full; under them the magic.
  constexpr float kHeart = 38, kLeft = 48;
  const int hearts = std::min(state.HealthRoom / 16, 20);
  const float top = hearts > 10 ? 14.0F : 32.0F;
  for (int index = 0; index < hearts; ++index) {
    const float x = kLeft + kHeart * static_cast<float>(index % 10), y = top + 33.0F * static_cast<float>(index / 10);
    const float full = std::clamp(static_cast<float>(state.Health - index * 16) / 16.0F, 0.0F, 1.0F);
    if (full < 1.0F) Part(canvas.Out, kPartHeartEmpty, canvas.At(x, y, 36, 34), kPicture);
    auto part = kPartHeart;
    part.Width *= full;
    Part(canvas.Out, part, canvas.At(x, y, 36 * full, 34), kPicture);
  }
  if (state.MagicRoom <= 0) return;
  const float under = top + (hearts > 10 ? 72.0F : 39.0F), wide = static_cast<float>(state.MagicRoom) * 3.9F;
  Quad(canvas.Out, canvas.At(kLeft + 1, under, wide + 4, 14), MenuColor(0x1A120C), kPicture);
  Quad(canvas.Out, canvas.At(kLeft + 3, under + 2, wide, 10), MenuColor(0x4A3522), kPicture);
  Quad(canvas.Out, canvas.At(kLeft + 3, under + 2, wide * static_cast<float>(state.Magic) / static_cast<float>(state.MagicRoom), 10), MenuColor(0x5FBE3C), kPicture);
}

using ControlRow = std::pair<Control, const char *>;
constexpr std::array<ControlRow, 8> kLeftControls{{{Control::Target, "Target, shield"}, {Control::ChangeItem, "Change item (hold: choose)"},
                                                   {Control::Move, "Move"}, {Control::DpadUp, ""}, {Control::DpadDown, ""},
                                                   {Control::DpadLeft, ""}, {Control::DpadRight, ""}, {Control::Map, "Map"}}};
constexpr std::array<ControlRow, 7> kRightControls{{{Control::UseItem, "Use item"}, {Control::Attack, "Sword"}, {Control::Jump, "Jump"},
                                                    {Control::Roll, "Action, roll (hold: sprint)"}, {Control::PutAway, "Put away"},
                                                    {Control::Camera, "Camera"}, {Control::Menu, "This menu"}}};

// The controller with a line from each button to what it does. What a button
// does while held stands smaller under it.
void DrawPad(const Canvas &canvas, const PadLook &pad) {
  using Button = PadLook::Button;
  constexpr UiColor kLeader = MenuColor(0xE8DCC2), kLeaderEdge = MenuColor(0x1A120C);
  constexpr float kCentreX = 1252, kCentreY = 548, kKeys = 290, kWords = 324, kRow = 42, kUnder = 24;
  canvas.Text(kCentreX, 270, 44, "Controls", TextAlign::Center);
  Rule(canvas.Out, canvas.Left + kCentreX * canvas.Dp, canvas.Top + 294 * canvas.Dp, 230 * canvas.Dp, canvas.Dp, kFill);

  UiPrimitive picture;
  picture.subsystem = oot3d::ui::UiSubsystem::GameplayHud;
  picture.role = oot3d::ui::UiPrimitiveRole::PauseBackground;
  picture.texture.semantic_name = std::string(PadArtTextureName(pad.Shape));
  picture.destination = canvas.At(kCentreX - kPadArtWidth * 0.5F, kCentreY - kPadArtHeight * 0.5F, kPadArtWidth, kPadArtHeight);
  picture.uv = {0, 0, 1, 1};
  picture.layer = kFill;
  canvas.Out.push_back(std::move(picture));
  const auto glyph = [&](float x, float y, float size, const std::string &text) {
    canvas.Text(x, y + size * 0.36F, size, text, TextAlign::Center);
  };
  constexpr std::array<PadPoint, 4> kFacePlaces{{{0, -kPadFace}, {-kPadFace, 0}, {kPadFace, 0}, {0, kPadFace}}};
  for (std::size_t index = 0; index < kFacePlaces.size(); ++index)
    canvas.Text(kCentreX + kPadUpper.X + kFacePlaces[index].X, kCentreY + kPadUpper.Y + kFacePlaces[index].Y + 8, 22, pad.FaceLetters[index],
                TextAlign::Center, canvas.Colors.Help);

  struct Entry {
    std::string Key, Does, Held;
  };
  const auto entry = [&](Button button) {
    Entry found;
    const auto look = [&](Control control, std::string words) {
      if (button == Button::None || pad.Buttons[static_cast<std::size_t>(control)] != button) return;
      std::string_view prompt = canvas.Pictures.Prompts[static_cast<std::size_t>(control)];
      if (const auto split = prompt.find('\t'); split != std::string_view::npos) {
        words = prompt.substr(split + 1);
        prompt = prompt.substr(0, split);
      }
      if (prompt.empty() || words.empty()) return;
      if (const auto held = words.find(" ("); held != std::string::npos) {
        if (found.Held.empty()) found.Held = "H" + words.substr(held + 3, words.size() - held - 4);
        words.resize(held);
      }
      found.Key = prompt;
      found.Does += (found.Does.empty() ? "" : ", ") + words;
    };
    for (const auto &[control, words] : kLeftControls) look(control, words);
    look(Control::TabPrevious, "Change item (hold: choose)");
    for (const auto &[control, words] : kRightControls) look(control, words);
    return found;
  };

  // One side, from its edge inwards: -1 the left, 1 the right.
  const auto side = [&](float way, Button menu, Button trigger, Button shoulder, std::span<const Button> upper, std::span<const Button> lower,
                        float upperEdge, float lowerEdge) {
    const auto x = [&](float out) { return kCentreX + way * out; };
    // Pale with a dark edge, to be seen where it crosses the pad's own lines.
    const auto stroke = [&](float left, float top, float width, float height) {
      Quad(canvas.Out, canvas.At(left - 1.5F, top - 1.5F, width + 3, height + 3), kLeaderEdge, kPicture);
      Quad(canvas.Out, canvas.At(left, top, width, height), kLeader, kLetters);
    };
    const auto across = [&](float from, float to, float y) { stroke(std::min(x(from), x(to)) - 1, y - 1, std::abs(from - to) + 2, 2); };
    const auto down = [&](float out, float from, float to) { stroke(x(out) - 1, std::min(from, to) - 1, 2, std::abs(from - to) + 2); };
    // Writes a row and says where its line starts.
    const auto write = [&](const Entry &row, float y) {
      glyph(x(kKeys), y, 28, row.Key);
      const auto align = way < 0 ? TextAlign::Right : TextAlign::Left;
      const float half = MeasureText(FontStyle::Heading, 28, row.Key) * 0.5F, words = std::max(kWords, kKeys + half + 10);
      canvas.Text(x(words), y + 10, 28, row.Does, align, canvas.Colors.Help, FontStyle::Body);
      if (!row.Held.empty()) canvas.Text(x(words), y + 10 + kUnder, 21, row.Held, align, canvas.Colors.Disabled, FontStyle::Body);
      return kKeys - half - 8;
    };
    const auto above = [&](Button button, float y, PadPoint end) {
      const auto row = entry(button);
      if (row.Key.empty()) return;
      across(write(row, y), end.X, y);
      down(end.X, y, kCentreY + end.Y);
    };
    above(menu, 338, {kPadMenu.X, kPadMenu.Y - 8});
    above(trigger, 382, {kPadTrigger.X, kPadTrigger.Y});
    above(shoulder, 426, {kPadShoulder.X, kPadShoulder.Y});

    float y = kCentreY + kPadUpper.Y;
    const auto group = [&](std::span<const Button> buttons, float level, float edge, bool under) {
      std::vector<Entry> rows;
      for (const auto button : buttons)
        if (auto row = entry(button); !row.Key.empty()) rows.push_back(std::move(row));
      if (rows.empty()) return;
      if (under) y = std::max(y, kCentreY + 180);
      const float first = y;
      float last = y, start = kKeys;
      for (const auto &row : rows) {
        start = std::min(start, write(row, y));
        last = y;
        y += kRow + (row.Held.empty() ? 0 : kUnder);
      }
      y += 10;
      if (under) {
        across(start, kPadLower.X, first);
        down(kPadLower.X, first, level + kPadStick);
        return;
      }
      if (rows.size() > 1) {
        // One line for the buttons that sit together.
        start -= 4;
        down(start, first - 13, last + 13);
      }
      const float from = std::clamp(level, first - 13, last + 13);
      across(start, edge, from);
    };
    group(upper, kCentreY + kPadUpper.Y, kPadUpper.X + upperEdge, false);
    group(lower, kCentreY + kPadLower.Y, kPadLower.X + lowerEdge, lower.size() == 1);
  };
  constexpr std::array<Button, 1> leftStick{Button::LeftStick}, rightStick{Button::RightStick};
  constexpr std::array<Button, 4> cross{Button::DpadUp, Button::DpadLeft, Button::DpadRight, Button::DpadDown};
  if (pad.Shape == PadShape::StickAbove)
    side(-1, Button::Back, Button::LeftTrigger, Button::LeftShoulder, leftStick, cross, kPadStick, kPadCross);
  else
    side(-1, Button::Back, Button::LeftTrigger, Button::LeftShoulder, cross, leftStick, kPadCross, kPadStick);
  side(1, Button::Start, Button::RightTrigger, Button::RightShoulder, pad.Face, rightStick, kPadFace + kPadFaceRadius, kPadStick);
}

void DrawControls(const Canvas &canvas) {
  if (canvas.Pictures.Pad) return DrawPad(canvas, *canvas.Pictures.Pad);
  canvas.Text(1252, 270, 44, "Controls", TextAlign::Center);
  Rule(canvas.Out, canvas.Left + 1252 * canvas.Dp, canvas.Top + 294 * canvas.Dp, 230 * canvas.Dp, canvas.Dp, kFill);
  const auto column = [&](const auto &rows, float x) {
    float y = 366;
    for (const auto &[control, label] : rows) {
      // The cross's prompts bring what the player set each direction to.
      // Both shoulder buttons change the item.
      const auto prompt = (control == Control::ChangeItem ? canvas.Pictures.Prompts[static_cast<std::size_t>(Control::TabPrevious)] + " " : "") +
                          canvas.Pictures.Prompts[static_cast<std::size_t>(control)];
      if (prompt.empty()) continue;
      const auto split = prompt.find('\t');
      canvas.Text(x + 78, y, 29, std::string_view(prompt).substr(0, split), TextAlign::Center);
      canvas.Text(x + 156, y, 28, split == std::string::npos ? std::string(label) : prompt.substr(split + 1), TextAlign::Left,
                  canvas.Colors.Help, FontStyle::Body);
      y += 53;
    }
  };
  column(kLeftControls, 740);
  column(kRightControls, 1270);
}

// In the order of the slots.
constexpr std::array<Standing, 23> kItemStanding{{{142}, {96}, {88}, {88, 8}, {250}, {72, 8}, {72, 8}, {72, 8}, {168}, {196, -10},
                                                  {100}, {102}, {86}, {90}, {102}, {102}, {102}, {134}, {134}, {134}, {134}, {114}, {120}}};

} // namespace

std::optional<std::uint8_t> PlayUi::DescribedItem(const Snapshot &state) const {
  if (mMotion.Drawn != Screen::Pause || mTab == Tab::System || (mTab == Tab::Equipment && state.Game == nullptr)) return std::nullopt;
  const auto cells = TabCells(mTab, state);
  if (mSelected >= cells.size() || !cells[mSelected].Owned) return std::nullopt;
  return cells[mSelected].Item;
}

void PlayUi::DrawPause(std::vector<UiPrimitive> &output, const Snapshot &state, const Look &look, float canvasWidth, float canvasHeight) const {
  const Canvas canvas(output, look, canvasWidth, canvasHeight);
  const Tab tab = mTab;
  const std::size_t selected = mSelected;
  const float open = Settle(mMotion.Shown), turned = Settle(mMotion.Turned), chosen = Settle(mMotion.Chosen);
  const auto *game = state.Game;
  std::array<std::string_view, static_cast<std::size_t>(Tab::Count)> pages{kPageCollection, kPageEquipment, kPageItems, kPageSystem};
  std::array<std::span<const PageSlot>, static_cast<std::size_t>(Tab::Count)> slots{kCollectionSlots, kEquipmentSlots, kItemsSlots, kSystemSlots};
  for (std::size_t index = 0; game != nullptr && index < pages.size(); ++index)
    pages[index] = game->PageOf(static_cast<Tab>(index)).Picture, slots[index] = game->PageOf(static_cast<Tab>(index)).Slots;
  const bool showsLink = tab == Tab::Equipment && game == nullptr;
  const auto page = static_cast<std::size_t>(tab);
  // The page before lies under this one until it has come up. The equipment's
  // shows Link through it, so nothing may stay behind that one.
  if (turned < 1.0F) {
    DrawWhole(canvas, pages[static_cast<std::size_t>(mMotion.Before)], kShade);
    if (showsLink) canvas.Move(0U, 1.0F - turned);
  }
  const auto content = output.size();
  DrawWhole(canvas, pages[page], kShade);
  const auto cells = TabCells(tab, state);
  for (std::size_t index = 0; index < cells.size() && index < slots[page].size(); ++index) {
    const auto &cell = cells[index];
    canvas.PaintedPlace(cell, slots[page][index]);
    if (index == selected) canvas.PaintedCursor(slots[page][index], mMotion.Cursor);
    const float x = cell.X + cell.Width * 0.5F, y = cell.Y + cell.Height * 0.5F;
    if (cell.What == Cell::Kind::Button) {
      canvas.Text(x, y + 12, 36, CommandName(cell.Run), TextAlign::Center, cell.Usable ? canvas.Colors.Text : canvas.Colors.Disabled);
      continue;
    }
    if (!cell.Owned) continue;
    const bool sword = cell.What == Cell::Kind::Gear && cell.GearType == 0U;
    const Standing standing = game != nullptr               ? game->StandingOf(tab, index, cell)
                              : cell.What == Cell::Kind::Item ? kItemStanding[index]
                              : sword                       ? Standing{174}
                              : cell.What == Cell::Kind::Gear ? Standing{132, 0, cell.GearType == 3U ? -6.0F : 0.0F}
                                                              : Standing{std::min(cell.Width, cell.Height) * 0.88F};
    canvas.ItemPicture(cell.Item, x + standing.X, y + standing.Y, standing.Size, canvas.Tint(cell), sword);
    canvas.Number(cell, cell.X + cell.Width - (game == nullptr && cell.Item == 0x01U ? 22.0F : 8.0F), cell.Y + cell.Height - 9, 36);
  }
  if (tab == Tab::System) DrawControls(canvas);
  else if (selected < cells.size() && cells[selected].Owned) {
    const auto &cell = cells[selected];
    auto text = canvas.Pictures.Text ? canvas.Pictures.Text(cell.Item) : ItemText{};
    if (cell.Name[0] != '\0') text = {cell.Name, cell.Words};
    const auto words = output.size();
    if (showsLink) {
      // Under Link, whom the opening shows.
      canvas.Words(960, 794, 520, text.Name, text.Description);
    } else {
      const float x = tab == Tab::Collection ? 396.0F : 1483.0F;
      if (look.Model == ItemModelView::State::Ready)
        canvas.Picture({.semantic_name = std::string(kItemModelTexture)}, {0, 0, 1, 1},
                       canvas.At(x - kItemModelSize * 0.5F, 402 - kItemModelSize * 0.5F, kItemModelSize, kItemModelSize),
                       cell.Usable ? MenuColor(cell.Color) : kOtherAgeModel);
      else if (look.Model == ItemModelView::State::None)
        canvas.ItemPicture(cell.Item, x, 420, 320, canvas.Tint(cell));
      canvas.Move(words, 1.0F, 0, 0, 0.90F + 0.10F * chosen, x, 420);
      canvas.Words(x, 620, 640, text.Name, text.Description);
    }
    canvas.Move(words, chosen, 0, (1.0F - chosen) * 12);
  }
  constexpr float kRight = 1852, kBaseline = 1050;
  if (showsLink)
    canvas.Hints({{Control::Camera, "Turn"}, {Control::Confirm, "Equip"}, {Control::Back, "Back"}}, kRight, kBaseline);
  else if (tab == Tab::Equipment)
    canvas.Hints({{Control::Confirm, "Wear or take off"}, {Control::Back, "Back"}}, kRight, kBaseline);
  else if (tab == Tab::Collection)
    canvas.Hints({{Control::Back, "Back"}}, kRight, kBaseline);
  else
    canvas.Hints({{Control::Confirm, "Select"}, {Control::Back, "Back"}}, kRight, kBaseline);
  canvas.Move(content, turned);
  // Opening, the page settles towards the eye and the paper comes down over it.
  canvas.Move(0U, open, 0, 0, 1.05F - 0.05F * open);
  const auto header = output.size();
  DrawHeader(canvas, tab, mMotion.TabAt, state);
  canvas.Move(header, open, 0, (open - 1.0F) * 150);
}

namespace {

// Where each song's carved plate lies on the game's 512 x 256 ocarina sheet.
struct PlatePosition {
  float X, Y;
};
constexpr std::array<PlatePosition, kSongCount> kPlates{{{0, 0}, {0, 120}, {64, 80}, {128, 40}, {0, 40}, {64, 0},
                                                         {64, 120}, {128, 80}, {0, 80}, {64, 40}, {128, 0}, {128, 120}}};

constexpr std::array<const char *, kSongCount> kSongWords{
    "The royal family's song.", "Turns day into night, and night into day.", "Carries Link to the Sacred Forest Meadow.",
    "Carries Link to the Desert Colossus.", "Calls Epona.", "Opens what time has closed.", "Carries Link to Death Mountain Crater.",
    "Carries Link to the graveyard.", "Lets Link talk with Saria.", "Brings rain and storms.", "Carries Link to Lake Hylia.",
    "Carries Link to the Temple of Time."};

// Two rows of six: the everyday songs, then the ones that carry Link away.
constexpr std::array<std::uint8_t, kSongCount> kSongOrder{0, 4, 8, 1, 5, 9, 2, 6, 10, 3, 7, 11};

std::array<float, 4> SongPlace(std::uint8_t song) {
  const auto at = static_cast<std::size_t>(std::find(kSongOrder.begin(), kSongOrder.end(), song) - kSongOrder.begin());
  return {960 + (static_cast<float>(at % 6U) - 2.5F) * 172 - 77, at < 6U ? 224.0F : 338.0F, 154, 88};
}

constexpr float kGearSize = 132, kGearStride = 197, kGearTop = 399;
float GearPlace(std::size_t index, std::size_t count) {
  return 960 + (static_cast<float>(index) - static_cast<float>(count - 1U) * 0.5F) * kGearStride - kGearSize * 0.5F;
}

UiRect SheetUv(float x, float y, float width, float height) {
  return {x / 512.0F, y / 256.0F, width / 512.0F, height / 256.0F};
}

void DrawSongs(const Canvas &canvas, std::uint8_t selected, const Snapshot &state, const std::array<float, 4> &cursor, float chosen) {
  Quad(canvas.Out, {0, 0, canvas.Width, canvas.Height}, MenuColor(0x0A0603, 0.46F), kShade);
  for (std::size_t index = 0; index < kSongOrder.size(); ++index) {
    const auto song = kSongOrder[index];
    const auto [x, y, width, height] = SongPlace(song);
    const auto place = canvas.At(x, y, width, height);
    const bool learned = state.Songs[song].Learned;
    SquareSlot(canvas.Out, place, canvas.Dp, song == selected && learned, kPanel);
    if (!learned) continue;
    auto plate = SheetUv(kPlates[song].X, kPlates[song].Y, 64, 35);
    if (state.Game != nullptr) {
      const auto &at = state.Game->LookOfSong(song).Plate;
      plate = {at[0], at[1], at[2], at[3]};
    }
    canvas.Picture(canvas.Pictures.OcarinaPage, plate, canvas.At(x + 9, y + 8, 136, 72));
  }
  Cursor(canvas.Out, canvas.At(cursor[0], cursor[1], cursor[2], cursor[3]), canvas.Dp, kCorners);
  // The box of the game's messages.
  Sheet(canvas.Out, kPlateSheet, 256, 256, {0, 0, 256, 63}, canvas.At(480, 488, 960, 356), kPanel, {1, 1, 1, 0.95F});
  const auto &song = state.Songs[selected];
  const auto words = canvas.Out.size();
  if (!song.Learned) {
    canvas.Text(960, 684, 34, "Not learned yet", TextAlign::Center, canvas.Colors.Disabled);
  } else {
    canvas.Text(960, 556, 38, canvas.Pictures.SongName ? canvas.Pictures.SongName(selected) : std::string{}, TextAlign::Center);
    // The game's red staff and clef: the notes sit from L, the lowest, to A.
    constexpr float kStaffTop = 612, kStep = 40;
    constexpr std::array<float, 5> kHeights{3.6F, 2.6F, 1.6F, 1.0F, 0.0F}; // lines below the first, as in the game
    for (int line = 0; line < 4; ++line)
      Quad(canvas.Out, canvas.At(610, kStaffTop + kStep * static_cast<float>(line) - 2, 700, 4), MenuColor(0xA82A24), kFill);
    Art(canvas.Out, kClefCell, canvas.At(626, kStaffTop - kStep * 0.8F, kStep * 2.4F, kStep * 4.6F), kPicture);
    const auto count = song.Notes.size();
    const float gap = count > 1U ? std::min(84.0F, 500.0F / static_cast<float>(count - 1U)) : 0.0F;
    for (std::size_t index = 0; index < count; ++index) {
      const auto note = std::min<std::size_t>(song.Notes[index], 4U);
      canvas.Text(770 + gap * static_cast<float>(index), kStaffTop + kStep * kHeights[note] + 15, 42,
                  canvas.Pictures.Prompts[static_cast<std::size_t>(Control::NoteL) + note], TextAlign::Center);
    }
    canvas.Text(960, 806, 27, state.Game != nullptr ? state.Game->LookOfSong(selected).Words : kSongWords[selected], TextAlign::Center, canvas.Colors.Help, FontStyle::Body);
  }
  canvas.Move(words, chosen);
  canvas.Hints({{Control::Move, "Choose a song"}, {Control::Confirm, "Keep its notes in view"}, {Control::Back, "Back"}}, 1852, 1050);
}

} // namespace

void PlayUi::AppendMapFooter(std::vector<UiPrimitive> &output, const Look &look, float canvasWidth, float canvasHeight,
                             float stretch) {
  const Canvas canvas(output, look, canvasWidth, canvasHeight);
  // Between the stones at both sides, from the first row of the game's tabs.
  constexpr float kLeft = 137.5F, kRight = 135.6F, kRow = 196.5F, kRows = 240.0F;
  const float row = canvasHeight / kRows, middle = canvasWidth * 0.5F;
  const UiRect strip{middle - kLeft * stretch * row, kRow * row, (kLeft + kRight) * stretch * row, (kRows - kRow) * row};
  Quad(output, strip, MenuColor(0x100800), kFill);
  Quad(output, {strip.x, strip.y, strip.width, 0.6F * row}, MenuColor(0x4A3216), kFill);
  // A direction's prompt goes on with a tab and what it does in the game.
  std::string keys;
  for (const auto control : {Control::DpadUp, Control::DpadDown}) {
    const auto &prompt = look.Prompts[static_cast<std::size_t>(control)];
    keys += prompt.substr(0, prompt.find('\t'));
  }
  if (keys.empty()) keys = look.Prompts[static_cast<std::size_t>(Control::Move)];
  const std::string line = "Change floor  " + keys + "      Back  " + look.Prompts[static_cast<std::size_t>(Control::Back)];
  canvas.Text((middle - canvas.Left) / canvas.Dp, (strip.y + strip.height * 0.62F - canvas.Top) / canvas.Dp, 34, line, TextAlign::Center);
}

void PlayUi::AppendOcarinaFooter(std::vector<UiPrimitive> &output, const Look &look, float canvasWidth, float canvasHeight) {
  const Canvas canvas(output, look, canvasWidth, canvasHeight);
  std::string notes;
  for (auto note = static_cast<std::size_t>(Control::NoteL); note <= static_cast<std::size_t>(Control::NoteA); ++note)
    notes += (notes.empty() ? "" : " ") + look.Prompts[note];
  const auto &sheet = look.Prompts[static_cast<std::size_t>(Control::Target)];
  const auto &stop = look.Prompts[static_cast<std::size_t>(Control::Back)];
  // Above the arrow of the song guide, whose staff has the lower middle.
  float y = 716;
  for (const auto &line : {"Songs  " + sheet, "Play  " + notes, "Stop  " + stop}) {
    canvas.Text(1804, y, 25, line, TextAlign::Right, canvas.Colors.Help);
    y += 42;
  }
}

void PlayUi::Advance(float seconds, const Snapshot &state) {
  constexpr float kOpening = 0.20F, kClosing = 0.13F, kTurning = 0.20F, kChoosing = 0.18F, kGliding = 0.040F;
  seconds = MotionStep(seconds);
  const bool fresh = mScreen != Screen::None && mScreen != mMotion.Drawn;
  if (fresh) mMotion = {.Drawn = mScreen};
  mMotion.Shown = std::clamp(mMotion.Shown + (mScreen != Screen::None ? seconds / kOpening : -seconds / kClosing), 0.0F, 1.0F);
  if (mScreen == Screen::None) {
    if (mMotion.Shown <= 0.0F) mMotion.Drawn = Screen::None;
    return;
  }
  const auto glide = [&](float &value, float target, bool jump) { value = jump ? target : GlideTo(value, target, seconds, kGliding); };
  const auto place = [&](const std::array<float, 4> &at, bool jump) {
    for (std::size_t index = 0; index < at.size(); ++index) glide(mMotion.Cursor[index], at[index], jump);
  };
  std::uint32_t choice = static_cast<std::uint32_t>(mSelected);
  if (mScreen == Screen::Pause) {
    const bool turn = !fresh && mMotion.Current != mTab;
    if (fresh) mMotion.Before = mTab;
    if (turn) mMotion.Before = mMotion.Current, mMotion.Turned = 0.0F;
    mMotion.Current = mTab;
    mMotion.Turned = std::min(1.0F, mMotion.Turned + seconds / kTurning);
    glide(mMotion.TabAt, static_cast<float>(mTab), fresh);
    choice += 0x100U * static_cast<std::uint32_t>(mTab);
    if (const auto cells = TabCells(mTab, state); mSelected < cells.size()) {
      const auto &cell = cells[mSelected];
      place({cell.X, cell.Y, cell.Width, cell.Height}, fresh || turn);
    }
  } else if (mScreen == Screen::SongSheet) {
    choice = mSong;
    place(SongPlace(mSong), fresh);
  } else if (mScreen == Screen::GearBar) {
    const auto count = WearableGear(state, mGearType).size();
    place({GearPlace(std::min(mSelected, count), count), kGearTop, kGearSize, kGearSize}, fresh);
  } else if (mScreen == Screen::ItemBar) {
    choice += 0x100U * mBow;
    glide(mMotion.Arrows, mArrows ? 1.0F : 0.0F, fresh);
    // The short way round; a row in a new order starts over.
    const auto count = static_cast<float>(std::max<std::size_t>(1U, BarItems(state).size()));
    const float target = static_cast<float>(mSelected);
    if (mMotion.RowAt - target > count * 0.5F) mMotion.RowAt -= count;
    if (target - mMotion.RowAt > count * 0.5F) mMotion.RowAt += count;
    glide(mMotion.RowAt, target, fresh || mMotion.Sorted != mLatestFirst);
    mMotion.Sorted = mLatestFirst;
  }
  if (choice != mMotion.Choice && !fresh) mMotion.Chosen = 0.0F;
  mMotion.Choice = choice;
  mMotion.Chosen = std::min(1.0F, mMotion.Chosen + seconds / kChoosing);
}

void PlayUi::Append(std::vector<UiPrimitive> &output, const Snapshot &state, const Look &look, float canvasWidth,
                    float canvasHeight) const {
  const Canvas canvas(output, look, canvasWidth, canvasHeight);
  if (mMotion.Drawn == Screen::None) return;
  if (mMotion.Drawn == Screen::Pause) return DrawPause(output, state, look, canvasWidth, canvasHeight);
  const float open = Settle(mMotion.Shown), chosenNow = Settle(mMotion.Chosen);
  // Everything over the shade rises a little as it comes.
  const auto arrive = [&] {
    if (output.empty()) return;
    canvas.Move(0U, open);
    canvas.Move(1U, 1.0F, 0, (1.0F - open) * 26);
  };
  if (mMotion.Drawn == Screen::SongSheet) {
    DrawSongs(canvas, mSong, state, mMotion.Cursor, chosenNow);
    arrive();
  } else if (mMotion.Drawn == Screen::ItemBar) {
    const auto cells = BarItems(state);
    if (cells.empty()) return;
    const auto selected = std::min(mSelected, cells.size() - 1U);
    Quad(output, {0, 0, canvasWidth, canvasHeight}, MenuColor(0x0A0603, 0.46F), kShade);
    // The chosen item stays in the middle and the row slides under it; the
    // ends meet, so that both sides are full.
    constexpr float kSize = 124, kStride = 197, kY = 403;
    const auto count = static_cast<int>(cells.size());
    const int before = std::min((count - 1) / 2, static_cast<int>((960 + canvas.Left / canvas.Dp + kSize) / kStride));
    const int after = std::min(count - 1 - before, static_cast<int>((960 + canvas.Left / canvas.Dp + kSize) / kStride));
    const float behind = std::clamp(mMotion.RowAt - static_cast<float>(selected), -static_cast<float>(count), static_cast<float>(count));
    const int slack = static_cast<int>(std::ceil(std::abs(behind)));
    for (int away = -before - slack; away <= after + slack; ++away) {
      const float at = static_cast<float>(away) - behind;
      // Beyond the ends one goes as the same one comes at the other side.
      const float seen = std::clamp(1.0F - std::max(at - static_cast<float>(after), -static_cast<float>(before) - at), 0.0F, 1.0F);
      if (seen <= 0.0F) continue;
      Cell cell = cells[static_cast<std::size_t>(((static_cast<int>(selected) + away) % count + count) % count)];
      const float middle = std::clamp(1.0F - std::abs(at), 0.0F, 1.0F);
      cell.Width = cell.Height = kSize + 14 * middle;
      cell.X = 960 + at * kStride + std::clamp(at, -1.0F, 1.0F) * 9.0F - cell.Width * 0.5F;
      cell.Y = kY + (kSize - cell.Height) * 0.5F;
      const auto from = output.size();
      canvas.Place(cell, false, false);
      canvas.Move(from, seen);
    }
    Cursor(output, canvas.At(960 - (kSize + 14) * 0.5F, kY - 7, kSize + 14, kSize + 14), canvas.Dp, kCorners);
    if (count > 1) {
      const float tall = 54, wide = 33;
      Part(output, kPartArrowLeft, canvas.At(960 - 106 - wide * 0.5F, kY + (kSize - tall) * 0.5F, wide, tall), kPicture);
      Part(output, kPartArrowRight, canvas.At(960 + 106 - wide * 0.5F, kY + (kSize - tall) * 0.5F, wide, tall), kPicture);
    }
    // The bow's arrows: a small row of their own under its name.
    const std::uint8_t bowSlot = state.Game != nullptr ? state.Game->BowSlot() : std::uint8_t{3U};
    auto arrows = mBar == Bar::Items && cells[selected].Slot == bowSlot ? BowArrows(state) : std::vector<Cell>{};
    auto shown = cells[selected].Item;
    for (std::size_t index = 0; index < arrows.size(); ++index) {
      constexpr float kArrow = 88, kArrowStride = 112;
      auto &cell = arrows[index];
      const bool chosen = HeldAs(cell, state).Item == HeldAs(cells[selected], state).Item;
      if (chosen) shown = cell.Item;
      if (mMotion.Arrows <= 0.02F) continue;
      cell.Width = cell.Height = kArrow;
      cell.X = 960 + (static_cast<float>(index) - static_cast<float>(arrows.size() - 1U) * 0.5F) * kArrowStride - kArrow * 0.5F;
      cell.Y = kY + kSize + 172;
      cell.Count = -1;
      const auto from = output.size();
      canvas.Place(cell, chosen, false);
      canvas.Move(from, mMotion.Arrows, 0, (mMotion.Arrows - 1.0F) * 20);
    }
    if (!mArrows && arrows.size() > 1U) {
      const auto from = output.size();
      canvas.Text(960, kY + kSize + 172, 32, "Arrows  " + look.Prompts[static_cast<std::size_t>(Control::Arrows)], TextAlign::Center,
                  canvas.Colors.Help);
      canvas.Move(from, 1.0F - mMotion.Arrows);
    }
    const auto text = look.Text ? look.Text(shown) : ItemText{};
    const auto name = output.size();
    canvas.Text(960, kY + kSize + 92, 60, text.Name, TextAlign::Center);
    canvas.Move(name, chosenNow);
    Rule(output, canvas.Left + 960 * canvas.Dp, canvas.Top + (kY + kSize + 120) * canvas.Dp, 90 * canvas.Dp, canvas.Dp, kPicture);
    canvas.Hints({{Control::Back, "Back"}}, 1852, 1050);
    canvas.Text(960, kY - 66, 32, std::string(mLatestFirst ? "Latest first" : "By type") + "  " + look.Prompts[static_cast<std::size_t>(Control::Sort)],
                TextAlign::Center, canvas.Colors.Help);
    arrive();
  } else if (mMotion.Drawn == Screen::GearBar) {
    // Few pieces: the row stays and the frame moves; gold is what Link wears.
    auto cells = WearableGear(state, mGearType);
    if (cells.empty()) return;
    const auto selected = std::min(mSelected, cells.size() - 1U);
    Quad(output, {0, 0, canvasWidth, canvasHeight}, MenuColor(0x0A0603, 0.46F), kShade);
    constexpr float kSize = kGearSize, kY = kGearTop;
    constexpr std::array<const char *, 4> kNames{"Swords", "Shields", "Tunics", "Boots"};
    for (std::size_t index = 0; index < cells.size(); ++index) {
      auto &cell = cells[index];
      cell.Width = cell.Height = kSize;
      cell.X = GearPlace(index, cells.size());
      cell.Y = kY;
      canvas.Place(cell, false, cell.Equipped);
    }
    Cursor(output, canvas.At(mMotion.Cursor[0], mMotion.Cursor[1], mMotion.Cursor[2], mMotion.Cursor[3]), canvas.Dp, kCorners);
    const auto text = look.Text ? look.Text(cells[selected].Item) : ItemText{};
    const auto name = output.size();
    canvas.Text(960, kY + kSize + 88, 60, text.Name, TextAlign::Center);
    canvas.Move(name, chosenNow);
    Rule(output, canvas.Left + 960 * canvas.Dp, canvas.Top + (kY + kSize + 116) * canvas.Dp, 90 * canvas.Dp, canvas.Dp, kPicture);
    canvas.Text(960, kY - 62, 32, kNames[mGearType & 3U], TextAlign::Center, canvas.Colors.Help);
    arrive();
  }
}

int WalletRoom(const Snapshot &state) noexcept {
  if (state.Game != nullptr) return state.Game->WalletRoom(state);
  constexpr std::array<int, 4> kWallet{99, 200, 500, 500};
  return kWallet[(state.Upgrades >> 12U) & 3U];
}

std::array<float, 2> PauseRupeePlace(const Snapshot &state) {
  return {1834.0F - 960.0F - MeasureText(FontStyle::Heading, 30, "/" + std::to_string(WalletRoom(state))) -
              MeasureText(FontStyle::Heading, 44, std::to_string(state.Rupees)) - 10.0F,
          60.0F};
}

} // namespace Oot3dNativeGame::Play
