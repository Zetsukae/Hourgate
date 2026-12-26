#include "mm3d_play_catalogue.h"

#include "mm3d_play_icons.h"

#include "enums.h"
#include "item_tables.h"
#include "oot3d_menu_pages.h"

#include <algorithm>

namespace Oot3dNativeGame::Mm3dPlay {
namespace {

using Play::Cell;
using Play::kNoItem;
using Play::Tab;

enum Item : std::uint8_t {
  kOcarina = 0x00, kBow = 0x01, kFireArrow = 0x02, kLightArrow = 0x04, kBomb = 0x06, kBombchu = 0x07, kStick = 0x08,
  kNut = 0x09, kBean = 0x0A, kKeg = 0x0C, kPictograph = 0x0D, kLens = 0x0E, kHookshot = 0x0F, kGreatFairySword = 0x10,
  kDekuMask = 0x32, kGoronMask, kZoraMask, kFierceDeityMask, kMaskOfTruth,
};
enum Slot : std::uint8_t {
  kSlotOcarina, kSlotBow, kSlotFireArrow, kSlotIceArrow, kSlotLightArrow, kSlotTradeA, kSlotBomb, kSlotBombchu, kSlotStick,
  kSlotNut, kSlotBean, kSlotTradeB, kSlotKeg, kSlotPictograph, kSlotLens, kSlotHookshot, kSlotGreatFairySword, kSlotTradeC,
};

int Capacity(const Play::Snapshot &state, std::uint8_t slot) {
  const auto level = [&](unsigned shift) { return (state.Upgrades >> shift) & 7U; };
  const auto of = [&](unsigned shift, std::array<int, 4> values) { return values[std::min(level(shift), 3U)]; };
  switch (slot) {
  case kSlotBow: return of(0U, {0, 30, 40, 50});
  case kSlotBomb:
  case kSlotBombchu: return of(3U, {0, 20, 30, 40});
  case kSlotStick: return of(17U, {10, 10, 20, 30});
  case kSlotNut: return of(20U, {20, 20, 30, 40});
  case kSlotBean: return 20;
  case kSlotKeg: return 1;
  default: return -1;
  }
}

const State &Of(const Play::Snapshot &state) { return static_cast<const State &>(state); }

bool Usable(const State &state, std::uint8_t item) {
  const auto form = static_cast<std::size_t>(state.Link);
  const auto &table = Mm3dRestoration::ItemUsabilityTable;
  if (form >= table.size() || item >= table[form].size() || !table[form][item]) return false;
  // The lairs of Majora, Odolwa, Twinmold, Goht and Gyorg.
  constexpr std::array<std::uint16_t, 5> kLairs{0x0BU, 0x1FU, 0x36U, 0x44U, 0x5FU};
  constexpr std::uint8_t kGiantsMask = 0x49U;
  if (state.WornMask == kGiantsMask) return item == kGiantsMask;
  if (item == kGiantsMask) return state.Scene == kLairs[2];
  if (item == kFierceDeityMask) return state.Link == Form::FierceDeity || std::find(kLairs.begin(), kLairs.end(), state.Scene) != kLairs.end();
  if (item >= kDekuMask && item < kGiantsMask) return !state.NoMasks;
  if (item >= 0x12U && item <= 0x30U) return !state.NoBottles;
  return item == kOcarina || item == kPictograph || !state.NoItems;
}

Cell ItemCell(const State &state, std::uint8_t slot) {
  Cell cell;
  cell.Slot = slot;
  cell.Item = slot >= kFirstBottleSlot ? state.Bottles[slot - kFirstBottleSlot] : state.Items[slot];
  cell.Owned = cell.Item != kNoItem;
  cell.Usable = cell.Owned && Usable(state, cell.Item);
  cell.Equipped = cell.Owned && state.HeldItem == cell.Item && state.HeldSlot == slot;
  if (const int capacity = Capacity(state, slot); cell.Owned && capacity >= 0) {
    cell.Count = state.Ammo[slot];
    cell.Full = cell.Count >= capacity;
  }
  return cell;
}

// An arrow of an element, shot with the bow's number of arrows.
Cell ArrowCell(const State &state, std::uint8_t slot) {
  Cell cell = ItemCell(state, slot);
  cell.Usable = cell.Usable && state.Items[kSlotBow] != kNoItem;
  return cell;
}

// The masks in the order the story hands them out: the four that change
// Link, then the others by the game's numbers.
constexpr std::array<std::uint8_t, 24> kMaskOrder = [] {
  std::array<std::uint8_t, 24> order{};
  for (std::size_t index = 0; index < order.size(); ++index) order[index] = static_cast<std::uint8_t>(kDekuMask + index);
  return order;
}();

Cell MaskCell(const State &state, std::uint8_t mask) {
  Cell cell;
  cell.What = Cell::Kind::Mask;
  cell.Item = mask;
  const auto at = std::find(state.Masks.begin(), state.Masks.end(), mask);
  cell.Owned = at != state.Masks.end();
  if (cell.Owned) cell.Slot = static_cast<std::uint8_t>(kFirstMaskSlot + (at - state.Masks.begin()));
  cell.Usable = cell.Owned && Usable(state, mask);
  cell.Equipped = cell.Owned && state.WornMask == mask;
  return cell;
}

Cell Keepsake(std::uint8_t item, bool owned, int count = -1) {
  Cell cell;
  cell.What = Cell::Kind::Keepsake;
  cell.Item = item;
  cell.Owned = cell.Usable = owned;
  cell.Count = count;
  return cell;
}

std::vector<Cell> Collection(const State &state) {
  const auto level = [&](unsigned shift) { return static_cast<std::uint8_t>(state.Upgrades >> shift & 7U); };
  const auto quest = [&](unsigned bit) { return (state.Quest >> bit & 1U) != 0U; };
  std::vector<Cell> cells;
  cells.push_back(Keepsake(static_cast<std::uint8_t>(0x4CU + state.Sword), state.Sword >= 1U && state.Sword <= 3U));
  cells.push_back(Keepsake(static_cast<std::uint8_t>(0x50U + state.Shield), state.Shield >= 1U && state.Shield <= 2U));
  cells.push_back(Keepsake(0x6DU, quest(18U)));
  // The remains as the compass has their temples: north Goht, east Twinmold,
  // south Odolwa, west Gyorg.
  for (const unsigned boss : {1U, 3U, 0U, 2U}) cells.push_back(Keepsake(static_cast<std::uint8_t>(0x5DU + boss), quest(boss)));
  cells.push_back(Keepsake(0x70U, true, static_cast<int>(state.Quest >> 28U)));
  cells.back().Of = "/4";
  cells.push_back(Keepsake(static_cast<std::uint8_t>(0x52U + level(0U)), level(0U) >= 1U && level(0U) <= 3U));
  cells.push_back(Keepsake(static_cast<std::uint8_t>(0x55U + level(3U)), level(3U) >= 1U && level(3U) <= 3U));
  cells.push_back(Keepsake(static_cast<std::uint8_t>(0x59U + level(12U)), level(12U) >= 1U && level(12U) <= 2U));
  struct Kind {
    const char *Name, *Words;
  };
  constexpr const char *kFifteen = "Fifteen bring back the Great Fairy near the temple.";
  constexpr std::array<Kind, kFairyKinds> kFairies{{{"", ""}, // the game's own words
                                                    {"Stray Fairies of Woodfall", kFifteen},
                                                    {"Stray Fairies of Snowhead", kFifteen},
                                                    {"Stray Fairies of Great Bay", kFifteen},
                                                    {"Stray Fairies of Stone Tower", kFifteen}}};
  for (std::size_t kind = 0; kind < kFairies.size(); ++kind) {
    const auto picture = static_cast<std::uint8_t>(kind == 0U ? 0x77U : kTempleFairies + kind - 1U);
    cells.push_back(Keepsake(picture, state.StrayFairies[kind] != 0U, kind == 0U ? -1 : state.StrayFairies[kind]));
    auto &cell = cells.back();
    cell.Of = "/15", cell.Full = cell.Count >= 15;
    cell.Name = kFairies[kind].Name, cell.Words = kFairies[kind].Words;
  }
  for (const bool ocean : {false, true}) {
    const int count = ocean ? state.OceanSkulltulas : state.SwampSkulltulas;
    cells.push_back(Keepsake(0x6EU, count != 0, count));
    auto &cell = cells.back();
    cell.Of = "/30", cell.Full = count >= 30;
    cell.Name = ocean ? "Ocean Spider House" : "Swamp Spider House";
    cell.Words = "Golden Skulltulas caught there. Thirty lift the curse.";
  }
  if (state.OceanSkulltulas != 0U) cells.back().Words = "Golden Skulltulas caught there. There are thirty.";
  return cells;
}

class Mm3dCatalogue final : public Play::Catalogue {
public:
  const Page &PageOf(Tab tab) const override {
    static const std::array<Page, static_cast<std::size_t>(Tab::Count)> pages{{
        {"Collection", Menu::kPageMajoraCollection, Menu::kMajoraCollectionSlots},
        {"Masks", Menu::kPageMajoraMasks, Menu::kMajoraMasksSlots},
        {"Items", Menu::kPageMajoraItems, Menu::kMajoraItemsSlots},
        {"System", Menu::kPageSystem, Menu::kSystemSlots},
    }};
    return pages[static_cast<std::size_t>(tab)];
  }

  std::vector<Cell> Cells(Tab tab, const Play::Snapshot &snapshot) const override {
    const auto &state = Of(snapshot);
    std::vector<Cell> cells;
    if (tab == Tab::System) {
      for (const auto command : {Play::Command::SaveState, Play::Command::LoadState, Play::Command::Notebook, Play::Command::Settings, Play::Command::Quit}) {
        Cell cell;
        cell.What = Cell::Kind::Button;
        cell.Owned = true;
        cell.Usable = (command != Play::Command::LoadState || state.HasState) && (command != Play::Command::Notebook || (state.Quest & (1U << 18U)) != 0U);
        cell.Run = command;
        cells.push_back(cell);
      }
    } else if (tab == Tab::Equipment) {
      for (const auto mask : kMaskOrder) cells.push_back(MaskCell(state, mask));
    } else if (tab == Tab::Items) {
      // Round the clock, then the bottles and what others asked for.
      for (const auto slot : {kSlotOcarina, kSlotBow, kSlotHookshot, kSlotBomb, kSlotBombchu, kSlotKeg, kSlotGreatFairySword, kSlotStick,
                              kSlotNut, kSlotBean, kSlotLens, kSlotPictograph}) {
        cells.push_back(ItemCell(state, slot));
        if (slot == kSlotBow) cells.back().Equipped = cells.back().Owned && IsBow(state.HeldItem);
      }
      for (std::uint8_t bottle = 0; bottle < kBottles; ++bottle) cells.push_back(ItemCell(state, static_cast<std::uint8_t>(kFirstBottleSlot + bottle)));
      for (const auto slot : {kSlotTradeA, kSlotTradeB, kSlotTradeC}) cells.push_back(ItemCell(state, slot));
    } else {
      cells = Collection(state);
    }
    const auto slots = PageOf(tab).Slots;
    if (cells.size() > slots.size()) cells.resize(slots.size());
    for (std::size_t index = 0; index < cells.size(); ++index) {
      cells[index].X = slots[index].X, cells[index].Y = slots[index].Y;
      cells[index].Width = slots[index].Width, cells[index].Height = slots[index].Height;
    }
    return cells;
  }

  Play::Standing StandingOf(Tab tab, std::size_t index, const Cell &cell) const override {
    const float size = std::min(cell.Width, cell.Height);
    if (tab == Tab::Equipment) return {size * (index < 4U ? 0.80F : 0.92F), 0.0F, index < 4U ? -6.0F : -3.0F};
    if (tab == Tab::Items) return {size * (index >= 12U ? 1.12F : 1.0F)};
    return {size * 0.90F};
  }

  std::vector<Cell> Holdable(const Play::Snapshot &snapshot, Play::Bar bar) const override {
    const auto &state = Of(snapshot);
    std::vector<Cell> cells;
    const auto add = [&](const Cell &cell) {
      if (cell.Usable) cells.push_back(cell);
    };
    if (bar == Play::Bar::Masks) {
      for (const auto mask : kMaskOrder) add(MaskCell(state, mask));
      return cells;
    }
    auto bow = ItemCell(state, kSlotBow);
    bow.Equipped = bow.Owned && IsBow(state.HeldItem);
    add(bow);
    for (const auto slot : {kSlotOcarina, kSlotHookshot, kSlotBomb, kSlotBombchu, kSlotKeg, kSlotStick, kSlotNut, kSlotBean, kSlotLens,
                            kSlotPictograph, kSlotGreatFairySword})
      add(ItemCell(state, slot));
    for (std::uint8_t bottle = 0; bottle < kBottles; ++bottle) add(ItemCell(state, static_cast<std::uint8_t>(kFirstBottleSlot + bottle)));
    for (const auto slot : {kSlotTradeA, kSlotTradeB, kSlotTradeC}) add(ItemCell(state, slot));
    return cells;
  }

  std::vector<Cell> Arrows(const Play::Snapshot &snapshot) const override {
    const auto &state = Of(snapshot);
    std::vector<Cell> cells;
    const auto bow = ItemCell(state, kSlotBow);
    if (!bow.Usable) return cells;
    cells.push_back(bow);
    for (const auto slot : {kSlotFireArrow, kSlotIceArrow, kSlotLightArrow})
      if (auto arrow = ArrowCell(state, slot); arrow.Usable) {
        arrow.Count = bow.Count, arrow.Full = bow.Full;
        cells.push_back(arrow);
      }
    return cells;
  }

  bool IsBow(std::uint8_t item) const override { return item >= kBow && item <= kLightArrow; }
  std::uint8_t BowSlot() const override { return kSlotBow; }
  int WalletRoom(const Play::Snapshot &state) const override {
    constexpr std::array<int, 4> kWallet{99, 200, 500, 500};
    return kWallet[(state.Upgrades >> 12U) & 3U];
  }

  const SongLook &LookOfSong(std::uint8_t song) const override {
    // Where the plates lie on the game's 256 x 256 sheet of the ocarina.
    static const auto plate = [](float x, float y) { return std::array<float, 4>{x / 256.0F, y / 256.0F, 54.0F / 256.0F, 35.0F / 256.0F}; };
    static const std::array<SongLook, Play::kSongCount> looks{{
        {plate(60, 97), "Back to the dawn of the first day."},
        {plate(60, 137), "Turns troubled spirits into masks."},
        {plate(116, 17), "Brings rain."},
        {plate(116, 137), "Rouses the giant turtle of Great Bay."},
        {plate(200, 33), "Slows the flow of time."},
        {plate(60, 177), "Calls Epona."},
        {plate(116, 57), "Wakes those who sleep. Opens Woodfall Temple."},
        {plate(116, 177), "Leaves an empty shell of Link behind."},
        {plate(200, 73), "Moves time on to an hour of your choice."},
        {plate(60, 217), "Carries Link to an owl statue."},
        {plate(116, 97), "Sends Gorons to sleep."},
        {plate(116, 217), "Calls the four giants."},
    }};
    return looks[song % looks.size()];
  }
};

} // namespace

std::uint8_t MaskOfForm(Form form) noexcept {
  switch (form) {
  case Form::FierceDeity: return kFierceDeityMask;
  case Form::Goron: return kGoronMask;
  case Form::Zora: return kZoraMask;
  case Form::Deku: return kDekuMask;
  default: return kNoItem;
  }
}

std::uint8_t MaskOfNumber(std::uint8_t number) noexcept {
  return number >= 1U && number <= 20U ? static_cast<std::uint8_t>(kMaskOfTruth + number - 1U) : kNoItem;
}

const Play::Catalogue &Catalogue() noexcept {
  static const Mm3dCatalogue catalogue;
  return catalogue;
}

} // namespace Oot3dNativeGame::Mm3dPlay
