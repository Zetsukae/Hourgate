#include "oot3d_play_ui.h"

#include "oot3d_menu_page_layout.h"

#include <algorithm>
#include <cmath>

namespace Oot3dNativeGame::Play {
namespace {

enum Item : std::uint8_t {
  kStick = 0x00, kNut = 0x01, kBomb = 0x02, kBow = 0x03, kFireArrow = 0x04, kSlingshot = 0x06, kFairyOcarina = 0x07,
  kOcarinaOfTime = 0x08, kBombchu = 0x09, kHookshot = 0x0A, kIceArrow = 0x0C, kBean = 0x10, kHammer = 0x11,
  kLightArrow = 0x12, kSoldOut = 0x2C, kFireBow = 0x38, kKokiriSword = 0x3B, kBrokenKnife = 0x55,
};
// Inventory slots of the save.
enum Slot : std::uint8_t {
  kSlotStick = 0, kSlotNut, kSlotBomb, kSlotBow, kSlotFireArrow, kSlotDin, kSlotSlingshot, kSlotOcarina, kSlotBombchu,
  kSlotHookshot, kSlotIceArrow, kSlotFarore, kSlotBoomerang, kSlotLens, kSlotBean, kSlotHammer, kSlotLightArrow,
  kSlotNayru, kSlotBottle, kSlotAdultTrade = 22, kSlotChildTrade = 23,
};

constexpr std::array<std::uint32_t, 8> kUpgradeShift{0, 3, 6, 9, 12, 14, 17, 20};
constexpr std::array<std::uint32_t, 8> kUpgradeMask{7, 7, 7, 7, 3, 7, 7, 7};
enum Upgrade { kQuiver, kBombBag, kStrength, kScale, kWallet, kBulletBag, kSticks, kNuts };

std::uint32_t Level(const Snapshot &state, Upgrade upgrade) {
  return (state.Upgrades >> kUpgradeShift[upgrade]) & kUpgradeMask[upgrade];
}

int Capacity(const Snapshot &state, std::uint8_t slot) {
  const auto of = [&](Upgrade upgrade, std::array<int, 4> values) { return values[std::min(Level(state, upgrade), 3U)]; };
  switch (slot) {
  case kSlotStick: return of(kSticks, {0, 10, 20, 30});
  case kSlotNut: return of(kNuts, {0, 20, 30, 40});
  case kSlotBomb: return of(kBombBag, {0, 20, 30, 40});
  case kSlotBow: return of(kQuiver, {0, 30, 40, 50});
  case kSlotSlingshot: return of(kBulletBag, {0, 30, 40, 50});
  case kSlotBombchu: return 50;
  case kSlotBean: return 10;
  default: return -1;
  }
}

bool UsableAt(const Snapshot &state, std::uint8_t item) {
  if (item >= state.ItemAge.size()) return false;
  const auto age = state.ItemAge[item];
  return age == 9U || age == (state.Child ? 1U : 0U);
}

Cell ItemCell(const Snapshot &state, std::uint8_t slot, float x, float y, float width, float height) {
  Cell cell;
  cell.X = x, cell.Y = y, cell.Width = width, cell.Height = height;
  cell.Slot = slot;
  cell.Item = state.Items[slot];
  cell.Owned = cell.Item != kNoItem;
  cell.Usable = cell.Owned && cell.Item != kSoldOut && UsableAt(state, cell.Item);
  cell.Equipped = cell.Owned && state.HeldItem == cell.Item && state.HeldSlot == slot;
  if (const int capacity = Capacity(state, slot); cell.Owned && capacity >= 0) {
    cell.Count = state.Ammo[slot];
    cell.Full = cell.Count >= capacity;
  }
  return cell;
}

// The bow with an arrow of an element: held with the bow's slot, as the
// game's own page does it.
Cell ArrowCell(const Snapshot &state, int element, float x, float y, float width, float height) {
  constexpr std::array<std::uint8_t, 3> slots{kSlotFireArrow, kSlotIceArrow, kSlotLightArrow};
  Cell cell = ItemCell(state, slots[static_cast<std::size_t>(element)], x, y, width, height);
  cell.Usable = cell.Usable && state.Items[kSlotBow] != kNoItem;
  cell.Equipped = state.HeldItem == kFireBow + element;
  return cell;
}

bool IsBow(std::uint8_t item, const Snapshot &state) {
  return state.Game != nullptr ? state.Game->IsBow(item) : item == kBow || (item >= kFireBow && item < kFireBow + 3U);
}
std::uint8_t BowSlot(const Snapshot &state) { return state.Game != nullptr ? state.Game->BowSlot() : static_cast<std::uint8_t>(kSlotBow); }

// A cell takes the place of the painted slot with its number: the cells of a
// tab and the slots of its page have the same order.
void Place(Cell &cell, const Menu::PageSlot &slot) {
  cell.X = slot.X, cell.Y = slot.Y, cell.Width = slot.Width, cell.Height = slot.Height;
}

Cell Keepsake(std::uint8_t item, bool owned, int count = -1) {
  Cell cell;
  cell.What = Cell::Kind::Keepsake;
  cell.Item = item;
  cell.Owned = cell.Usable = owned;
  cell.Count = count;
  return cell;
}

std::vector<Cell> ItemCells(const Snapshot &state) {
  std::vector<Cell> cells;
  const auto add = [&](std::uint8_t slot) { cells.push_back(ItemCell(state, slot, 0, 0, 0, 0)); };
  // Top left what only the child uses, beside it the bow with its arrows and
  // what else only the adult uses, below what both do.
  for (const auto slot : {kSlotStick, kSlotSlingshot, kSlotBean, kSlotBoomerang, kSlotBow}) add(slot);
  for (int element = 0; element < 3; ++element) cells.push_back(ArrowCell(state, element, 0, 0, 0, 0));
  for (const auto slot : {kSlotHammer, kSlotHookshot, kSlotBomb, kSlotBombchu, kSlotNut, kSlotLens, kSlotDin, kSlotFarore, kSlotNayru}) add(slot);
  for (std::uint8_t bottle = 0; bottle < 4; ++bottle) add(static_cast<std::uint8_t>(kSlotBottle + bottle));
  add(kSlotChildTrade);
  add(kSlotAdultTrade);
  for (std::size_t index = 0; index < cells.size(); ++index) Place(cells[index], Menu::kItemsSlots.at(index));
  return cells;
}

std::vector<Cell> GearCells(const Snapshot &state) {
  std::vector<Cell> cells;
  constexpr std::array<std::uint8_t, 4> first{0x3B, 0x3E, 0x41, 0x44};
  for (std::uint8_t type = 0; type < 4; ++type) {
    for (std::uint8_t value = 1; value <= 3; ++value) {
      Cell cell;
      cell.What = Cell::Kind::Gear;
      Place(cell, Menu::kEquipmentSlots[cells.size()]);
      cell.GearType = type;
      cell.GearValue = value;
      cell.Item = static_cast<std::uint8_t>(first[type] + value - 1);
      cell.Owned = ((state.OwnedGear >> (type * 4U)) & (1U << (value - 1U))) != 0U;
      cell.Usable = cell.Owned && UsableAt(state, cell.Item);
      cell.Equipped = ((state.EquippedGear >> (type * 4U)) & 0xFU) == value;
      if (type == 0 && value == 3 && state.GiantsKnife) cell.Item = kBrokenKnife;
      cells.push_back(cell);
    }
  }
  return cells;
}

std::vector<Cell> CollectionCells(const Snapshot &state) {
  std::vector<Cell> cells;
  const auto quest = [&](int bit) { return (state.Quest & (1U << bit)) != 0U; };
  cells.push_back(Keepsake(0x71, state.GoldSkulltulas > 0, state.GoldSkulltulas));
  // The pieces of the next heart: its picture stays, dim while there are none.
  const int pieces = static_cast<int>(state.Quest >> 28U);
  cells.push_back(Keepsake(0x73, true, pieces));
  cells.back().Of = "/4";
  cells.back().Usable = pieces != 0;
  const auto ocarina = state.Items[kSlotOcarina];
  cells.push_back(Keepsake(ocarina == kOcarinaOfTime ? kOcarinaOfTime : kFairyOcarina, ocarina != kNoItem));
  // The six medallions in the ring of the game's own page, the light on top.
  for (const int medallion : {5, 0, 1, 2, 3, 4}) cells.push_back(Keepsake(static_cast<std::uint8_t>(0x66 + medallion), quest(medallion)));
  for (int stone = 0; stone < 3; ++stone) cells.push_back(Keepsake(static_cast<std::uint8_t>(0x6C + stone), quest(18 + stone)));
  const auto upgrade = [&](Upgrade which, std::uint8_t first) {
    const auto level = Level(state, which);
    cells.push_back(Keepsake(static_cast<std::uint8_t>(first + std::max(level, 1U) - 1U), level != 0U));
  };
  upgrade(kStrength, 0x50);
  upgrade(kScale, 0x53);
  upgrade(kBulletBag, 0x47);
  upgrade(kQuiver, 0x4A);
  upgrade(kBombBag, 0x4D);
  upgrade(kWallet, 0x56);
  cells.push_back(Keepsake(0x6F, quest(21)));
  cells.push_back(Keepsake(0x70, quest(22)));
  for (std::size_t index = 0; index < cells.size(); ++index) Place(cells[index], Menu::kCollectionSlots.at(index));
  return cells;
}

std::vector<Cell> SystemCells(const Snapshot &state) {
  std::vector<Cell> cells;
  for (const auto command : {Command::Save, Command::LoadState, Command::Map, Command::Settings, Command::Quit}) {
    Cell cell;
    cell.What = Cell::Kind::Button;
    Place(cell, Menu::kSystemSlots[cells.size()]);
    cell.Owned = true;
    cell.Usable = command != Command::LoadState || state.HasState;
    cell.Run = command;
    cells.push_back(cell);
  }
  return cells;
}

} // namespace

std::vector<Cell> TabCells(Tab tab, const Snapshot &state) {
  if (state.Game != nullptr) return state.Game->Cells(tab, state);
  switch (tab) {
  case Tab::Collection: return CollectionCells(state);
  case Tab::Equipment: return GearCells(state);
  case Tab::Items: return ItemCells(state);
  case Tab::System: return SystemCells(state);
  default: return {};
  }
}

std::vector<Cell> HoldableItems(const Snapshot &state) {
  if (state.Game != nullptr) return state.Game->Holdable(state, Bar::Items);
  constexpr std::array<std::uint8_t, 13> before{kSlotStick, kSlotSlingshot, kSlotBoomerang, kSlotHammer, kSlotHookshot, kSlotNut,
                                               kSlotBomb, kSlotBombchu, kSlotBean, kSlotDin, kSlotFarore, kSlotNayru, kSlotLens};
  std::vector<Cell> cells;
  const auto add = [&](Cell cell) {
    if (cell.Usable) cells.push_back(cell);
  };
  auto bow = ItemCell(state, kSlotBow, 0, 0, 0, 0);
  bow.Equipped = bow.Owned && state.HeldSlot == kSlotBow && IsBow(state.HeldItem, state);
  add(bow);
  for (const auto slot : before) add(ItemCell(state, slot, 0, 0, 0, 0));
  for (std::uint8_t bottle = 0; bottle < 4; ++bottle) add(ItemCell(state, static_cast<std::uint8_t>(kSlotBottle + bottle), 0, 0, 0, 0));
  add(ItemCell(state, kSlotChildTrade, 0, 0, 0, 0));
  add(ItemCell(state, kSlotAdultTrade, 0, 0, 0, 0));
  return cells;
}

HoldItem HeldAs(const Cell &cell, const Snapshot &state) {
  if (state.Game != nullptr) return {cell.Item, cell.Slot};
  switch (cell.Item) {
  case kFireArrow: return {kFireBow, kSlotBow};
  case kIceArrow: return {kFireBow + 1U, kSlotBow};
  case kLightArrow: return {kFireBow + 2U, kSlotBow};
  default: return {cell.Item, cell.Slot};
  }
}

std::vector<Cell> BowArrows(const Snapshot &state) {
  if (state.Game != nullptr) return state.Game->Arrows(state);
  std::vector<Cell> cells;
  if (auto bow = ItemCell(state, kSlotBow, 0, 0, 0, 0); bow.Usable) {
    cells.push_back(bow);
    for (int element = 0; element < 3; ++element)
      if (auto arrow = ArrowCell(state, element, 0, 0, 0, 0); arrow.Usable) {
        arrow.Count = bow.Count, arrow.Full = bow.Full;
        cells.push_back(arrow);
      }
  }
  return cells;
}

std::vector<Cell> WearableGear(const Snapshot &state, std::uint8_t type) {
  auto cells = GearCells(state);
  std::erase_if(cells, [&](const Cell &cell) { return cell.GearType != type || !cell.Usable; });
  return cells;
}

void PutOnItemButton(ItemPage &page, std::uint8_t slot) {
  auto &button = page[kPageButtons[2]];
  if (const auto was = std::find(page.begin(), page.end(), slot); was != page.end()) *was = button;
  button = slot;
  // All slots but the arrows' and the ocarina's have a place; 0x18 and 0x19
  // are the iron and the hover boots.
  const auto missing = [&]() -> std::uint8_t {
    for (std::uint8_t each = 0; each <= 0x19U; ++each)
      if (each != kSlotFireArrow && each != kSlotIceArrow && each != kSlotLightArrow && each != kSlotOcarina &&
          std::find(page.begin(), page.end(), each) == page.end())
        return each;
    return kNoItem;
  };
  for (std::size_t place = 0; place < page.size(); ++place)
    if (place != kPageButtons[2] && page[place] != kNoItem && std::count(page.begin(), page.end(), page[place]) > 1)
      page[place] = missing();
}

std::vector<Cell> PlayUi::BarItems(const Snapshot &state) const {
  auto cells = mBar == Bar::Masks && state.Game != nullptr ? state.Game->Holdable(state, mBar) : HoldableItems(state);
  // The bow is shown as it will be held.
  for (auto &cell : cells)
    if (mBar == Bar::Items && cell.Slot == BowSlot(state)) cell.Item = Held(cell, state).Item;
  if (mLatestFirst) {
    const auto rank = [&](const Cell &cell) {
      const auto &recent = mRecent[static_cast<std::size_t>(mBar)];
      return std::find(recent.begin(), recent.end(), HeldAs(cell, state).Item) - recent.begin();
    };
    std::stable_sort(cells.begin(), cells.end(), [&](const Cell &a, const Cell &b) { return rank(a) < rank(b); });
  }
  return cells;
}

HoldItem PlayUi::Held(const Cell &cell, const Snapshot &state) const {
  if (cell.Slot != BowSlot(state)) return HeldAs(cell, state);
  const auto arrows = BowArrows(state);
  for (const auto &arrow : arrows)
    if (HeldAs(arrow, state).Item == mBow) return HeldAs(arrow, state);
  return arrows.empty() ? HoldItem{cell.Item, cell.Slot} : HeldAs(arrows.front(), state);
}

namespace {
void Note(std::vector<std::uint8_t> &recent, std::uint8_t item) {
  if (item == kNoItem || (!recent.empty() && recent.front() == item)) return;
  std::erase(recent, item);
  recent.insert(recent.begin(), item);
}
} // namespace

void PlayUi::NoteHeldItem(std::uint8_t item, const Snapshot &state) {
  auto &recent = mRecent[static_cast<std::size_t>(Bar::Items)];
  if (IsBow(item, state)) {
    if (item != mBow) std::erase(recent, mBow);
    mBow = item;
  }
  Note(recent, item);
}

void PlayUi::NoteWornMask(std::uint8_t mask) { Note(mRecent[static_cast<std::size_t>(Bar::Masks)], mask); }

std::optional<HoldItem> PlayUi::PreviousItem(const Snapshot &state, Bar bar) const {
  if (bar == Bar::Masks) {
    // The mask worn comes off, else the last one goes on again.
    if (state.Game == nullptr) return std::nullopt;
    const auto masks = state.Game->Holdable(state, bar);
    const auto find = [&](std::uint8_t mask) -> std::optional<HoldItem> {
      for (const auto &cell : masks)
        if (cell.Item == mask) return HoldItem{cell.Item, cell.Slot, true};
      return std::nullopt;
    };
    if (state.WornMask != kNoItem) return find(state.WornMask);
    for (const auto mask : mRecent[static_cast<std::size_t>(bar)])
      if (const auto found = find(mask)) return found;
    return std::nullopt;
  }
  const auto cells = HoldableItems(state);
  for (const auto item : mRecent[static_cast<std::size_t>(Bar::Items)]) {
    if (item == state.HeldItem) continue;
    for (const auto &cell : cells)
      if (const auto held = Held(cell, state); held.Item == item) return held;
  }
  return std::nullopt;
}

void PlayUi::OpenItemBar(const Snapshot &state, Bar bar) {
  mScreen = Screen::ItemBar;
  mBar = bar;
  mArrows = false;
  mBowBefore = mBow;
  mAge = 0U;
  mSelected = 0U;
  const auto cells = BarItems(state);
  for (std::size_t index = 0; index < cells.size(); ++index)
    if (cells[index].Equipped) mSelected = index;
}

bool PlayUi::OpenGearBar(std::uint8_t type, const Snapshot &state) {
  const auto cells = WearableGear(state, type);
  if (cells.size() < 2U) return false;
  mScreen = Screen::GearBar;
  mGearType = type;
  mAge = 0U;
  mSelected = 0U;
  for (std::size_t index = 0; index < cells.size(); ++index)
    if (cells[index].Equipped) mSelected = index;
  return true;
}

void PlayUi::OpenSongSheet(const Snapshot &state) {
  mScreen = Screen::SongSheet;
  mAge = 0U;
  for (std::uint8_t song = 0; !state.Songs[mSong].Learned && song < kSongCount; ++song)
    if (state.Songs[song].Learned) mSong = song;
}

void PlayUi::OpenPause() {
  mScreen = Screen::Pause;
  mAge = 0U;
  mSelected = mTabSelected[static_cast<std::size_t>(mTab)];
}

PlayUi::Way PlayUi::Step(const Pad &pad) {
  constexpr float kPushed = 0.5F;
  Way way = Way::None;
  if (pad.Left || (pad.StickX < -kPushed && std::abs(pad.StickX) >= std::abs(pad.StickY))) way = Way::Left;
  else if (pad.Right || (pad.StickX > kPushed && std::abs(pad.StickX) >= std::abs(pad.StickY))) way = Way::Right;
  else if (pad.Up || pad.StickY > kPushed) way = Way::Up;
  else if (pad.Down || pad.StickY < -kPushed) way = Way::Down;
  // A held direction repeats after a quarter of a second, ten times a second.
  if (way != mWay) {
    mWay = way;
    mRepeat = 0U;
    return way;
  }
  if (way == Way::None || ++mRepeat < 16U) return Way::None;
  mRepeat = 10U;
  return way;
}

void PlayUi::Move(const std::vector<Cell> &cells, Way way) {
  if (mSelected >= cells.size()) return;
  const auto &from = cells[mSelected];
  const float x = from.X + from.Width * 0.5F, y = from.Y + from.Height * 0.5F;
  float best = 1.0e9F;
  std::size_t target = mSelected;
  for (std::size_t index = 0; index < cells.size(); ++index) {
    if (index == mSelected) continue;
    const auto &to = cells[index];
    const float dx = to.X + to.Width * 0.5F - x, dy = to.Y + to.Height * 0.5F - y;
    const bool sideways = way == Way::Left || way == Way::Right;
    const float along = way == Way::Left ? -dx : way == Way::Right ? dx : way == Way::Up ? -dy : dy;
    // A place beside this one, not merely further along: past its edge.
    const bool beyond = way == Way::Left    ? to.X + to.Width <= from.X + 1.0F
                        : way == Way::Right ? to.X >= from.X + from.Width - 1.0F
                        : way == Way::Up    ? to.Y + to.Height <= from.Y + 1.0F
                                            : to.Y >= from.Y + from.Height - 1.0F;
    if (!beyond) continue;
    const float gap = sideways ? std::max({0.0F, to.Y - (from.Y + from.Height), from.Y - (to.Y + to.Height)})
                               : std::max({0.0F, to.X - (from.X + from.Width), from.X - (to.X + to.Width)});
    const float across = std::abs(sideways ? dy : dx);
    const float cost = along + across * 0.5F + gap * 6.0F;
    if (cost < best) best = cost, target = index;
  }
  mSelected = target;
}

void PlayUi::SelectTab(int offset, const Snapshot &state) {
  constexpr int count = static_cast<int>(Tab::Count);
  mTabSelected[static_cast<std::size_t>(mTab)] = mSelected;
  mTab = static_cast<Tab>((static_cast<int>(mTab) + offset + count) % count);
  mSelected = std::min(mTabSelected[static_cast<std::size_t>(mTab)], TabCells(mTab, state).size() - 1U);
}

Result PlayUi::Update(const Pad &pad, const Snapshot &state) {
  Result result;
  if (mAge == 0U) {
    // What is held while a screen opens is not a press in it.
    mPrevious = pad;
    mWay = Way::None;
    mHeldSinceOpen = Step(pad) != Way::None;
  }
  ++mAge;
  const auto pressed = [&](bool Pad::*button) { return pad.*button && !(mPrevious.*button); };
  const Way way = Step(pad);

  if (mScreen == Screen::ItemBar) {
    const auto cells = BarItems(state);
    if (cells.empty()) {
      Close();
    } else {
      mSelected = std::min(mSelected, cells.size() - 1U);
      const auto arrows = BowArrows(state);
      const bool closing = mArrows && pressed(&Pad::B);
      if (pressed(&Pad::X) && mBar == Bar::Items && cells[mSelected].Slot == BowSlot(state) && arrows.size() > 1U) {
        mArrows = !mArrows;
        result.Sound = mArrows ? Cue::Accept : Cue::Close;
      } else if (closing) {
        mArrows = false;
        result.Sound = Cue::Close;
      } else if (mArrows) {
        if (way == Way::Left || way == Way::Right) {
          std::size_t at = 0U;
          for (std::size_t index = 0; index < arrows.size(); ++index)
            if (HeldAs(arrows[index], state).Item == mBow) at = index;
          mBow = HeldAs(arrows[(at + (way == Way::Right ? 1U : arrows.size() - 1U)) % arrows.size()], state).Item;
          result.Sound = Cue::Move;
        }
      } else if (pressed(&Pad::Y)) {
        const auto slot = cells[mSelected].Slot;
        mLatestFirst = !mLatestFirst;
        const auto sorted = BarItems(state);
        for (std::size_t index = 0; index < sorted.size(); ++index)
          if (sorted[index].Slot == slot) mSelected = index;
        result.Sound = Cue::Move;
      } else if (way == Way::Left || way == Way::Right) {
        mSelected = (mSelected + (way == Way::Right ? 1U : cells.size() - 1U)) % cells.size();
        result.Sound = Cue::Move;
      }
      if (!closing && pressed(&Pad::B)) {
        mBow = mBowBefore;
        Close();
        result.Sound = Cue::Close;
      } else if (!pad.Change || pressed(&Pad::A)) {
        const auto cell = BarItems(state)[mSelected];
        const auto chosen = mBar == Bar::Masks ? HoldItem{cell.Item, cell.Slot, true} : Held(cell, state);
        if (chosen.Slot != BowSlot(state)) mBow = mBowBefore;
        if (chosen.Mask ? !cell.Equipped : chosen.Item != state.HeldItem || chosen.Slot != state.HeldSlot) {
          result.Hold = chosen;
          result.Sound = Cue::Accept;
        }
        Close();
      }
    }
  } else if (mScreen == Screen::GearBar) {
    // Link may be walking as it opens: that direction counts once let go of.
    mHeldSinceOpen = mHeldSinceOpen && mWay != Way::None;
    const auto cells = WearableGear(state, mGearType);
    if (cells.empty()) {
      Close();
    } else {
      mSelected = std::min(mSelected, cells.size() - 1U);
      const bool right = pressed(&Pad::R) || (way == Way::Right && !mHeldSinceOpen);
      const bool left = pressed(&Pad::L) || (way == Way::Left && !mHeldSinceOpen);
      if (right != left) {
        mSelected = (mSelected + (right ? 1U : cells.size() - 1U)) % cells.size();
        result.Sound = Cue::Move;
      }
      if (pressed(&Pad::B)) {
        Close();
        result.Sound = Cue::Close;
      } else if (!pad.Change || pressed(&Pad::A)) {
        const auto &chosen = cells[mSelected];
        if (!chosen.Equipped) result.Equip = EquipGear{chosen.GearType, chosen.GearValue};
        Close();
      }
    }
  } else if (mScreen == Screen::SongSheet) {
    // Two rows of six: the everyday songs, then the ones that carry Link away.
    // The game's order has them in columns: rows 0 and 1 of each row's four.
    constexpr std::array<std::uint8_t, kSongCount> shown{0, 4, 8, 1, 5, 9, 2, 6, 10, 3, 7, 11};
    const auto at = static_cast<std::size_t>(std::find(shown.begin(), shown.end(), mSong) - shown.begin());
    auto next = at;
    if (way == Way::Left) next = at % 6U == 0U ? at + 5U : at - 1U;
    if (way == Way::Right) next = at % 6U == 5U ? at - 5U : at + 1U;
    if (way == Way::Up || way == Way::Down) next = (at + 6U) % 12U;
    if (next != at) {
      mSong = shown[next];
      result.Sound = Cue::Move;
    }
    if (pressed(&Pad::B) || pressed(&Pad::ZL) || pressed(&Pad::Start)) {
      Close();
      result.Sound = Cue::Close;
    } else if (pressed(&Pad::A)) {
      if (state.Songs[mSong].Learned) {
        result.ShowSong = mSong;
        result.Sound = Cue::Accept;
        Close();
      } else {
        result.Sound = Cue::Refuse;
      }
    }
  } else if (mScreen == Screen::Pause) {
    if (pressed(&Pad::L) || pressed(&Pad::R)) {
      SelectTab(pressed(&Pad::L) ? -1 : 1, state);
      result.Sound = Cue::Move;
    }
    const auto cells = TabCells(mTab, state);
    mSelected = std::min(mSelected, cells.size() - 1U);
    if (way != Way::None) {
      const auto before = mSelected;
      Move(cells, way);
      if (before != mSelected) result.Sound = Cue::Move;
    }
    const auto &cell = cells[mSelected];
    if (pressed(&Pad::B) || pressed(&Pad::Start)) {
      mTabSelected[static_cast<std::size_t>(mTab)] = mSelected;
      Close();
      result.Sound = Cue::Close;
    } else if (pressed(&Pad::A)) {
      if (cell.What == Cell::Kind::Button) {
        if (cell.Usable) result.Run = cell.Run;
        result.Sound = cell.Usable ? Cue::Accept : Cue::Refuse;
      } else if (cell.What != Cell::Kind::Keepsake) {
        result.Sound = cell.Usable ? Cue::Accept : Cue::Refuse;
        if (cell.Usable && cell.What == Cell::Kind::Mask) {
          result.Hold = HoldItem{cell.Item, cell.Slot, true};
          Close();
        } else if (cell.Usable && !cell.Equipped) {
          if (cell.What == Cell::Kind::Item) result.Hold = HeldAs(cell, state);
          else result.Equip = EquipGear{cell.GearType, cell.GearValue};
        }
      }
    }
  }
  mPrevious = pad;
  return result;
}

} // namespace Oot3dNativeGame::Play
