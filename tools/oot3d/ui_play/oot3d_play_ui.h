#pragma once

// The play screens of the modern controls: the bar that changes the one item
// button's item, the song sheet of the ocarina and the pause menu with its
// four tabs. This part knows no guest memory: it takes a snapshot of the
// game's state and the held buttons once per guest refresh, answers with what
// the player asked for, and draws itself from the game's own pictures.

#include "oot3d_item_model_view.h"
#include "oot3d_menu_pad_art.h"
#include "oot3d_menu_page_layout.h"
#include "oot3d_ui/ui_primitives.h"
#include "three_ds_input.h"

#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace Oot3dNativeGame::Play {

inline constexpr std::uint8_t kNoItem = 0xFFU;
inline constexpr std::size_t kInventorySlots = 24U;
inline constexpr std::size_t kSongCount = 12U;

enum class Screen : std::uint8_t { None, ItemBar, GearBar, SongSheet, Pause };
enum class Tab : std::uint8_t { Collection, Equipment, Items, System, Count };

struct Song {
  bool Learned = false;
  // The game's note types: 0 L, 1 R, 2 Y, 3 X, 4 A.
  std::vector<std::uint8_t> Notes;
};

class Catalogue;

struct Snapshot {
  // What stands on the screens of a game other than Ocarina of Time; without
  // one they are Ocarina of Time's.
  const Catalogue *Game = nullptr;
  bool Child = false;
  std::array<std::uint8_t, kInventorySlots> Items{};
  std::array<std::uint8_t, 16> Ammo{};
  std::uint16_t EquippedGear = 0U; // one nibble a category
  std::uint16_t OwnedGear = 0U;    // one bit a piece
  std::uint32_t Upgrades = 0U;
  std::int16_t Rupees = 0;
  std::uint32_t Quest = 0U;
  std::int16_t GoldSkulltulas = 0;
  bool GiantsKnife = false; // the third sword is the breakable knife
  std::uint8_t ButtonB = kNoItem;
  bool HasState = false; // a save state to load
  // What the item button holds.
  std::uint8_t HeldItem = kNoItem;
  std::uint8_t HeldSlot = kNoItem;
  // Per item: 0 adult Link, 1 child Link, 9 both.
  std::array<std::uint8_t, 0x48> ItemAge{};
  // Hearts in quarters of a heart, and magic; the menu draws them only for
  // another game than Ocarina of Time, whose own stand over it.
  std::int16_t Health = 0, HealthRoom = 0, Magic = 0, MagicRoom = 0;
  // The mask Link wears, and Majora's 24 masks by their places.
  std::uint8_t WornMask = kNoItem;
  std::array<std::uint8_t, 24> Masks{};
  // In the order of the game's song page: column + 4 x row.
  std::array<Song, kSongCount> Songs{};
};

// One guest refresh's held controls.
struct Pad {
  bool Up = false, Down = false, Left = false, Right = false;
  bool A = false, B = false, X = false, Y = false, L = false, R = false, ZL = false, Start = false;
  bool Change = false; // the button that opened the bar
  float StickX = 0.0F, StickY = 0.0F; // -1..1, up positive
};

struct HoldItem {
  std::uint8_t Item = kNoItem;
  std::uint8_t Slot = kNoItem;
  bool Mask = false; // worn or taken off, not held
};
struct EquipGear {
  std::uint8_t Type = 0U;  // sword, shield, tunic, boots
  std::uint8_t Value = 0U; // 1..3
};
enum class Command : std::uint8_t { None, Save, LoadState, Map, Settings, Quit, SaveState, Notebook };
enum class Cue : std::uint8_t { None, Move, Accept, Refuse, Close };

struct Result {
  std::optional<HoldItem> Hold;
  std::optional<EquipGear> Equip;
  std::optional<std::uint8_t> ShowSong;
  Command Run = Command::None;
  Cue Sound = Cue::None;
};

struct ItemText {
  std::string Name;
  std::string Description;
};

// The controls the screens name, as text that may carry button glyphs.
enum class Control : std::uint8_t {
  Target, UseItem, ChangeItem, Move, Camera, PutAway, Attack, Jump, Roll, Arrows,
  DpadUp, DpadDown, DpadLeft, DpadRight, Map, Menu, Confirm, Back, Sort,
  TabPrevious, TabNext, NoteL, NoteR, NoteY, NoteX, NoteA, Count
};

// What the wallet holds at most, and where the pause menu's rupee goes: its
// right edge and middle, in a picture 1080 high, from the picture's centre.
[[nodiscard]] int WalletRoom(const Snapshot &state) noexcept;
[[nodiscard]] std::array<float, 2> PauseRupeePlace(const Snapshot &state);

// The controller in the player's hands, for the drawing on the System tab.
struct PadLook {
  using Button = ThreeDsRecomp::Input::GamepadButton;
  Menu::PadShape Shape = Menu::PadShape::StickAbove;
  // The button each control is on; None leaves it out.
  std::array<Button, static_cast<std::size_t>(Control::Count)> Buttons = [] {
    std::array<Button, static_cast<std::size_t>(Control::Count)> none{};
    none.fill(Button::None);
    return none;
  }();
  // The four face buttons by their places: north, west, east, south.
  std::array<Button, 4> Face{Button::Y, Button::X, Button::B, Button::A};
  std::array<std::string, 4> FaceLetters; // empty where the picture has symbols
};

struct Look {
  oot3d::ui::UiTextureIdentity ItemIcons;   // icon_item_menu00
  oot3d::ui::UiTextureIdentity OcarinaPage; // menu_okarina_parts00
  // Where an item stands on ItemIcons, in texture coordinates; the sheet of
  // Ocarina of Time without one.
  std::function<std::optional<std::array<float, 4>>(std::uint8_t)> IconPlace;
  std::function<ItemText(std::uint8_t)> Text;
  std::function<std::string(std::uint8_t)> SongName;
  std::array<std::string, static_cast<std::size_t>(Control::Count)> Prompts;
  // Whether the item the pause menu describes stands there as a model.
  ItemModelView::State Model = ItemModelView::State::None;
  std::optional<PadLook> Pad; // none with a keyboard or touch: a plain list
};

// One place of a pause tab; also what the directions move between. Its
// rectangle is in the pixels of a 1920 x 1080 picture.
struct Cell {
  enum class Kind : std::uint8_t { Item, Gear, Keepsake, Button, Mask } What = Kind::Item;
  float X = 0.0F, Y = 0.0F, Width = 0.0F, Height = 0.0F;
  std::uint8_t Item = kNoItem;
  std::uint8_t Slot = kNoItem;
  std::uint8_t GearType = 0U, GearValue = 0U;
  bool Owned = false;
  bool Usable = false;   // by Link at this age
  bool Equipped = false; // on the item button, or worn
  int Count = -1;
  const char *Of = ""; // after the count
  bool Full = false;
  // Said instead of the game's words for the item, and its colour.
  const char *Name = "", *Words = "";
  std::uint32_t Color = 0xFFFFFFU;
  Command Run = Command::None;
};

// How large an item's picture stands in its painted slot, and how far from
// the middle; in dp.
struct Standing {
  float Size, X = 0.0F, Y = 0.0F;
};

// The row under the change button: what it changes.
enum class Bar : std::uint8_t { Items, Masks, Count };

// Another game's things on these screens.
class Catalogue {
public:
  struct Page {
    const char *Name = "";
    std::string_view Picture;
    std::span<const Menu::PageSlot> Slots;
  };
  // A song's plate on the game's sheet, in texture coordinates.
  struct SongLook {
    std::array<float, 4> Plate{};
    const char *Words = "";
  };
  virtual ~Catalogue() = default;
  [[nodiscard]] virtual const Page &PageOf(Tab tab) const = 0;
  [[nodiscard]] virtual std::vector<Cell> Cells(Tab tab, const Snapshot &state) const = 0;
  [[nodiscard]] virtual Standing StandingOf(Tab tab, std::size_t index, const Cell &cell) const = 0;
  // What the bar offers now, by type.
  [[nodiscard]] virtual std::vector<Cell> Holdable(const Snapshot &state, Bar bar) const = 0;
  [[nodiscard]] virtual std::vector<Cell> Arrows(const Snapshot &state) const = 0;
  [[nodiscard]] virtual bool IsBow(std::uint8_t item) const = 0;
  [[nodiscard]] virtual std::uint8_t BowSlot() const = 0;
  [[nodiscard]] virtual int WalletRoom(const Snapshot &state) const = 0;
  [[nodiscard]] virtual const SongLook &LookOfSong(std::uint8_t song) const = 0;
};

[[nodiscard]] std::vector<Cell> TabCells(Tab tab, const Snapshot &state);
// The items the button can hold now, by type. The bow is one of them, with
// whatever arrow it has.
[[nodiscard]] std::vector<Cell> HoldableItems(const Snapshot &state);
// What the button holds for a cell: an arrow is the bow with that element.
[[nodiscard]] HoldItem HeldAs(const Cell &cell, const Snapshot &state);
// The bow with its plain arrows and with each element Link has.
[[nodiscard]] std::vector<Cell> BowArrows(const Snapshot &state);
// The swords, shields, tunics or boots Link can wear now.
[[nodiscard]] std::vector<Cell> WearableGear(const Snapshot &state, std::uint8_t type);

// The game's own item page, 24 places of inventory slots that the save keeps
// for each age. Four of its places are the buttons Y, X, I and II, and every
// new area fills the buttons from there again.
using ItemPage = std::array<std::uint8_t, 24>;
inline constexpr std::array<std::uint8_t, 4> kPageButtons{17, 11, 5, 23};
// Puts a slot on I; what I had goes where the slot was. No slot stays twice.
void PutOnItemButton(ItemPage &page, std::uint8_t slot);

// How large a model's picture is, of a screen 1080 high.
inline constexpr float kItemModelSize = 432.0F;

class PlayUi {
public:
  [[nodiscard]] Screen Current() const noexcept { return mScreen; }
  [[nodiscard]] Tab CurrentTab() const noexcept { return mTab; }
  [[nodiscard]] std::uint8_t SelectedSong() const noexcept { return mSong; }
  [[nodiscard]] std::size_t SelectedCell() const noexcept { return mSelected; }

  void OpenItemBar(const Snapshot &state, Bar bar = Bar::Items);
  [[nodiscard]] Bar CurrentBar() const noexcept { return mBar; }
  // False when there is nothing to choose between.
  bool OpenGearBar(std::uint8_t type, const Snapshot &state);
  void OpenSongSheet(const Snapshot &state);
  void OpenPause();
  void Close() noexcept { mScreen = Screen::None; }
  // The item held before the present one, if it can still be used.
  [[nodiscard]] std::optional<HoldItem> PreviousItem(const Snapshot &state, Bar bar = Bar::Items) const;
  // Once per refresh in play, so that the bar can put the latest first.
  void NoteHeldItem(std::uint8_t item, const Snapshot &state);
  void NoteWornMask(std::uint8_t mask);

  Result Update(const Pad &pad, const Snapshot &state);
  // The movement, once per presented frame. What is asked for takes effect in
  // Update at once; this only leads the eye there.
  void Advance(float seconds, const Snapshot &state);
  // The screen on show: a closed one is seen until it has faded.
  [[nodiscard]] Screen Drawn() const noexcept { return mMotion.Drawn; }

  // The item the pause menu shows large beside its words, if any.
  [[nodiscard]] std::optional<std::uint8_t> DescribedItem(const Snapshot &state) const;

  void Append(std::vector<oot3d::ui::UiPrimitive> &output, const Snapshot &state, const Look &look, float canvasWidth,
              float canvasHeight) const;
  // The strip under a dungeon's map, in place of the game's three tabs. Its
  // page is `stretch` times as wide as it is tall.
  static void AppendMapFooter(std::vector<oot3d::ui::UiPrimitive> &output, const Look &look, float canvasWidth,
                              float canvasHeight, float stretch);
  // The line under the game while the ocarina is played.
  static void AppendOcarinaFooter(std::vector<oot3d::ui::UiPrimitive> &output, const Look &look, float canvasWidth,
                                  float canvasHeight);

private:
  struct Motion {
    Screen Drawn = Screen::None;
    float Shown = 0.0F;  // 0 closed to 1 open
    Tab Current = Tab::Items, Before = Tab::Items;
    float Turned = 1.0F; // from the tab before to this one
    float TabAt = 0.0F;  // where the open tab's mark is
    std::uint32_t Choice = 0U;
    float Chosen = 1.0F; // since the choice changed
    std::array<float, 4> Cursor{}; // its place, as a cell's
    float RowAt = 0.0F;  // what stands in the middle of the bar's row
    bool Sorted = false;
    float Arrows = 0.0F;
  };
  void DrawPause(std::vector<oot3d::ui::UiPrimitive> &output, const Snapshot &state, const Look &look, float canvasWidth, float canvasHeight) const;
  enum class Way : std::uint8_t { None, Up, Down, Left, Right };
  [[nodiscard]] Way Step(const Pad &pad);
  [[nodiscard]] std::vector<Cell> BarItems(const Snapshot &state) const;
  [[nodiscard]] HoldItem Held(const Cell &cell, const Snapshot &state) const;
  void Move(const std::vector<Cell> &cells, Way way);
  void SelectTab(int offset, const Snapshot &state);

  Motion mMotion;
  Screen mScreen = Screen::None;
  Tab mTab = Tab::Items;
  std::size_t mSelected = 0U;
  std::array<std::size_t, static_cast<std::size_t>(Tab::Count)> mTabSelected{};
  std::uint8_t mSong = 0U;
  std::uint8_t mGearType = 0U;
  bool mHeldSinceOpen = false; // a direction the gear bar does not count yet
  bool mLatestFirst = false;
  bool mArrows = false;        // the bow's arrows are open under the bar
  std::uint8_t mBow = 0x03U;   // the bow as it was last held
  std::uint8_t mBowBefore = 0x03U; // as the bar opened
  Bar mBar = Bar::Items;
  std::array<std::vector<std::uint8_t>, static_cast<std::size_t>(Bar::Count)> mRecent; // latest first
  Pad mPrevious{};
  Way mWay = Way::None;
  std::uint32_t mRepeat = 0U;
  std::uint32_t mAge = 0U; // refreshes since it opened
};

} // namespace Oot3dNativeGame::Play
