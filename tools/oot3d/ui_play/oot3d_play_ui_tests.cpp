// The play screens of the modern controls apart from the game: the item bar,
// the song sheet, the pause tabs and their primitives.
#include "oot3d_play_ui.h"

#include "oot3d_play_cinematic.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

void TestItemModels(); // oot3d_item_model_tests.cpp

namespace {

using namespace Oot3dNativeGame::Play;

void Expect(bool condition, const char *what) {
  if (!condition) throw std::runtime_error(what);
}

// Child Link with a stick, a nut, bombs, the bow with fire, a boomerang.
Snapshot ChildState() {
  Snapshot state;
  state.Child = true;
  state.Items.fill(kNoItem);
  state.ItemAge.fill(9U);
  const auto item = [&](std::size_t slot, std::uint8_t id, std::uint8_t age) {
    state.Items[slot] = id;
    state.ItemAge[id] = age;
  };
  item(0, 0x00, 1), item(1, 0x01, 9), item(2, 0x02, 9), item(3, 0x03, 0), item(4, 0x04, 0), item(12, 0x0E, 1);
  state.Ammo[0] = 8, state.Ammo[1] = 20, state.Ammo[2] = 6;
  state.Upgrades = (1U << 3U) | (1U << 17U) | (1U << 20U) | (2U << 12U);
  state.OwnedGear = 0x1121U;
  state.EquippedGear = 0x1121U;
  state.HeldItem = 0x02, state.HeldSlot = 2;
  state.Rupees = 55;
  state.Songs[0] = {true, {3, 4, 2, 3, 4, 2}};
  return state;
}

void TestItemBar() {
  auto state = ChildState();
  const auto items = HoldableItems(state);
  Expect(items.size() == 4U, "the child holds the stick, boomerang, nut and bomb, not the bow");
  for (const auto &cell : items) {
    if (cell.Item == 0x01) Expect(cell.Count == 20 && cell.Full, "twenty nuts are all the child can carry");
    if (cell.Item == 0x02) Expect(cell.Count == 6 && !cell.Full && cell.Equipped, "the bomb is on the button");
  }
  PlayUi ui;
  ui.OpenItemBar(state);
  Pad pad;
  pad.Change = true;
  Expect(!ui.Update(pad, state).Hold && ui.Current() == Screen::ItemBar, "holding the button keeps the bar open");
  pad.StickX = 1.0F;
  Expect(ui.Update(pad, state).Sound == Cue::Move, "the stick moves");
  pad.StickX = 0.0F;
  (void)ui.Update(pad, state);
  pad.Change = false;
  const auto chosen = ui.Update(pad, state);
  Expect(chosen.Hold && chosen.Hold->Item != 0x02 && ui.Current() == Screen::None, "letting go takes the item");

  ui.NoteHeldItem(0x01, state);
  ui.NoteHeldItem(0x02, state);
  const auto previous = ui.PreviousItem(state);
  Expect(previous && previous->Item == 0x01 && previous->Slot == 1, "a tap goes back to the item before");

  ui.OpenItemBar(state);
  pad.Change = true;
  (void)ui.Update(pad, state);
  pad.B = true;
  Expect(!ui.Update(pad, state).Hold && ui.Current() == Screen::None, "B leaves the item as it was");
}

void TestGearBar() {
  auto state = ChildState();
  PlayUi ui;
  Expect(!ui.OpenGearBar(3, state) && ui.Current() == Screen::None, "one pair of boots is nothing to choose from");
  state.OwnedGear = 0x7777U;
  Expect(WearableGear(state, 3).size() == 3U && WearableGear(state, 3).front().GearValue == 1U, "the ordinary boots come first");
  Pad pad;
  pad.Change = true;
  pad.StickX = 1.0F; // walking as it opens
  Expect(ui.OpenGearBar(3, state), "three pairs open it");
  for (int refresh = 0; refresh < 40; ++refresh) Expect(ui.Update(pad, state).Sound == Cue::None, "walking on does not choose");
  pad.StickX = 0.0F;
  (void)ui.Update(pad, state);
  pad.StickX = 1.0F;
  Expect(ui.Update(pad, state).Sound == Cue::Move, "a new push does");
  pad.StickX = 0.0F;
  pad.Change = false;
  const auto worn = ui.Update(pad, state);
  Expect(worn.Equip && worn.Equip->Type == 3U && worn.Equip->Value == 2U && ui.Current() == Screen::None, "letting go puts them on");
  pad.Change = true;
  Expect(ui.OpenGearBar(2, state), "tunics too");
  (void)ui.Update(pad, state);
  pad.Change = false;
  Expect(!ui.Update(pad, state).Equip, "the same tunic stays on");
}

void TestItemPage() {
  // The page of a save that had one slot twice.
  ItemPage page{0x00, 0x01, 0x19, 0x03, 0x05, 0x02, 0x06, 0x08, 0x09, 0x0B, 0x0C, 0x02,
                0x0D, 0x0E, 0x0F, 0x11, 0x12, 0xFF, 0x13, 0x14, 0x15, 0x16, 0x17, 0xFF};
  const auto check = [&](std::uint8_t slot) {
    PutOnItemButton(page, slot);
    Expect(page[kPageButtons[2]] == slot, "the chosen slot is on the button's place");
    for (std::uint8_t each = 0; each <= 0x19U; ++each) {
      const bool placed = each != 4U && each != 7U && each != 10U && each != 16U;
      Expect(std::count(page.begin(), page.end(), each) == (placed ? 1 : 0), "every slot has one place");
    }
  };
  for (const std::uint8_t slot : {3, 3, 2, 9, 0x18, 3}) check(slot);
}

void TestAdultBow() {
  auto state = ChildState();
  state.Child = false;
  int bows = 0;
  for (const auto &cell : HoldableItems(state)) bows += cell.Slot == 3U || cell.Item == 0x04 ? 1 : 0;
  Expect(bows == 1, "the bow is one item, whatever arrows it has");
  Expect(BowArrows(state).size() == 2U && BowArrows(ChildState()).empty(), "plain arrows and fire, for the adult");
  PlayUi ui;
  state.HeldItem = 0x03, state.HeldSlot = 3;
  ui.OpenItemBar(state);
  Pad pad;
  pad.Change = true;
  (void)ui.Update(pad, state);
  const auto press = [&](bool Pad::*button) {
    pad.*button = true;
    auto result = ui.Update(pad, state);
    pad.*button = false;
    (void)ui.Update(pad, state);
    return result;
  };
  Expect(press(&Pad::X).Sound == Cue::Accept, "X opens the arrows");
  Expect(press(&Pad::Right).Sound == Cue::Move && ui.Current() == Screen::ItemBar, "a direction chooses among them");
  Expect(press(&Pad::B).Sound == Cue::Close && ui.Current() == Screen::ItemBar, "B goes back to the bar");
  pad = {};
  const auto chosen = ui.Update(pad, state);
  Expect(chosen.Hold && chosen.Hold->Item == 0x38 && chosen.Hold->Slot == 3, "an element is held in the bow's slot");

  // The bow keeps its arrow while another item is held.
  ui.NoteHeldItem(0x38, state);
  ui.NoteHeldItem(0x02, state);
  state.HeldItem = 0x02, state.HeldSlot = 2;
  const auto previous = ui.PreviousItem(state);
  Expect(previous && previous->Item == 0x38 && previous->Slot == 3, "a tap goes back to the bow with fire");

  // Leaving the bar leaves the arrow as well.
  ui.OpenItemBar(state);
  pad.Change = true;
  (void)ui.Update(pad, state);
  (void)press(&Pad::Right);
  (void)press(&Pad::X);
  (void)press(&Pad::Right);
  (void)press(&Pad::B);
  Expect(!press(&Pad::B).Hold && ui.Current() == Screen::None, "B leaves the bar");
  Expect(ui.PreviousItem(state)->Item == 0x38, "and the arrow is the one from before");
}

void TestSongSheet() {
  const auto state = ChildState();
  PlayUi ui;
  ui.OpenSongSheet(state);
  Pad pad;
  (void)ui.Update(pad, state);
  pad.A = true;
  const auto shown = ui.Update(pad, state);
  Expect(shown.ShowSong && *shown.ShowSong == 0 && ui.Current() == Screen::None, "A shows a learned song");
  ui.OpenSongSheet(state);
  pad = {};
  (void)ui.Update(pad, state);
  pad.Right = true;
  (void)ui.Update(pad, state);
  pad = {};
  (void)ui.Update(pad, state);
  pad.A = true;
  const auto refused = ui.Update(pad, state);
  Expect(!refused.ShowSong && refused.Sound == Cue::Refuse && ui.Current() == Screen::SongSheet, "an unlearned song stays closed");
}

void TestPause() {
  const auto state = ChildState();
  PlayUi ui;
  ui.OpenPause();
  Expect(ui.CurrentTab() == Tab::Items, "it opens on the items");
  Pad pad;
  (void)ui.Update(pad, state);
  // Every tab: each place can be reached, none lies on another or outside.
  for (std::size_t index = 0; index < static_cast<std::size_t>(Tab::Count); ++index) {
    const auto cells = TabCells(static_cast<Tab>(index), state);
    for (std::size_t a = 0; a < cells.size(); ++a) {
      Expect(cells[a].X >= 0 && cells[a].X + cells[a].Width <= 1920 && cells[a].Y >= 128 && cells[a].Y + cells[a].Height <= 1080,
             "a place lies outside the picture");
      for (std::size_t b = a + 1; b < cells.size(); ++b)
        Expect(cells[a].X + cells[a].Width <= cells[b].X || cells[b].X + cells[b].Width <= cells[a].X ||
                   cells[a].Y + cells[a].Height <= cells[b].Y || cells[b].Y + cells[b].Height <= cells[a].Y,
               "two places overlap");
    }
  }
  // The adult's bow is refused, the stick taken.
  std::size_t steps = 0;
  const auto press = [&](bool Pad::*button) {
    pad = {};
    (void)ui.Update(pad, state);
    pad.*button = true;
    return ui.Update(pad, state);
  };
  while (TabCells(Tab::Items, state)[ui.SelectedCell()].Item != 0x00 && steps++ < 20U) (void)press(steps % 2 ? &Pad::Up : &Pad::Left);
  const auto stick = press(&Pad::A);
  Expect(stick.Hold && stick.Hold->Item == 0x00 && stick.Hold->Slot == 0, "A puts the stick on the button");
  (void)press(&Pad::Right);
  (void)press(&Pad::Right);
  Expect(press(&Pad::A).Sound == Cue::Refuse, "the bow is not for the child");
  (void)press(&Pad::R);
  Expect(ui.CurrentTab() == Tab::System, "R goes to the next tab");
  Expect(press(&Pad::A).Run == Command::Save, "the first button saves");
  (void)press(&Pad::Down);
  const auto load = press(&Pad::A);
  Expect(load.Run == Command::None && load.Sound == Cue::Refuse, "without a save state there is nothing to load");
  Expect(press(&Pad::Start).Sound == Cue::Close && ui.Current() == Screen::None, "Start closes it");
}

void TestDrawing() {
  const auto state = ChildState();
  Look look;
  look.Text = [](std::uint8_t) { return ItemText{"Name", "Words\nand more"}; };
  look.SongName = [](std::uint8_t) { return std::string("Song"); };
  look.Prompts.fill("A");
  const auto check = [&](PlayUi &ui, const char *what) {
    for (int frame = 0; frame < 12; ++frame) ui.Advance(1.0F / 30.0F, state);
    std::vector<oot3d::ui::UiPrimitive> primitives;
    ui.Append(primitives, state, look, 240.0F * 16.0F / 9.0F, 240.0F);
    Expect(!primitives.empty(), what);
    for (const auto &primitive : primitives)
      Expect(std::isfinite(primitive.destination.x) && std::isfinite(primitive.destination.width) &&
                 std::isfinite(primitive.uv.width) && primitive.destination.width >= 0.0F && primitive.destination.height >= 0.0F,
             what);
  };
  PlayUi ui;
  ui.OpenItemBar(state);
  check(ui, "the item bar");
  auto booted = state;
  booted.OwnedGear = 0x7777U;
  Expect(ui.OpenGearBar(3, booted), "the boots");
  check(ui, "the gear bar");
  ui.OpenSongSheet(state);
  check(ui, "the song sheet");
  ui.OpenPause();
  Pad pad;
  (void)ui.Update(pad, state);
  for (int tab = 0; tab < 4; ++tab) {
    check(ui, "a pause tab");
    pad.R = true;
    (void)ui.Update(pad, state);
    pad.R = false;
    (void)ui.Update(pad, state);
  }
  // The System tab with each pad: the drawing instead of the list.
  while (ui.CurrentTab() != Tab::System) {
    pad.R = true;
    (void)ui.Update(pad, state);
    pad.R = false;
    (void)ui.Update(pad, state);
  }
  const auto pads = [&] {
    for (int frame = 0; frame < 12; ++frame) ui.Advance(1.0F / 30.0F, state);
    std::vector<oot3d::ui::UiPrimitive> primitives;
    ui.Append(primitives, state, look, 240.0F * 16.0F / 9.0F, 240.0F);
    return std::count_if(primitives.begin(), primitives.end(), [](const auto &primitive) {
      return Oot3dNativeGame::Menu::PadShapeFromTextureName(primitive.texture.semantic_name).has_value();
    });
  };
  Expect(pads() == 0, "a keyboard has the list");
  using Oot3dNativeGame::Menu::PadShape;
  for (const auto shape : {PadShape::StickAbove, PadShape::CrossAbove, PadShape::PlayStation}) {
    const auto &art = Oot3dNativeGame::Menu::PadArtFor(shape);
    Expect(art.Width != 0U && art.Rgba8.size() == static_cast<std::size_t>(art.Width) * art.Height * 4U, "a pad's picture");
    look.Pad.emplace().Shape = shape;
    check(ui, "a pad with nothing on it");
    look.Pad->Buttons.fill(PadLook::Button::A);
    check(ui, "a pad with everything on one button");
    Expect(pads() == 1, "a pad is drawn");
  }
  Expect(WalletRoom(state) == 500, "the giant's wallet holds 500");
}

void TestMotion() {
  const auto state = ChildState();
  Look look;
  look.Text = [](std::uint8_t) { return ItemText{"A name", "Words."}; };
  PlayUi ui;
  const auto drawn = [&] {
    std::vector<oot3d::ui::UiPrimitive> primitives;
    ui.Append(primitives, state, look, 240.0F * 16.0F / 9.0F, 240.0F);
    float alpha = 0.0F;
    for (const auto &primitive : primitives) alpha = std::max(alpha, primitive.color.alpha);
    return std::pair{primitives.size(), alpha};
  };
  const auto pass = [&](float seconds) {
    for (; seconds > 0.0F; seconds -= 0.01F) ui.Advance(0.01F, state);
  };
  Expect(drawn().first == 0U, "nothing is open");
  ui.OpenPause();
  pass(0.02F);
  const auto first = drawn().second;
  Expect(first > 0.0F && first < 0.6F, "the menu does not come in softly");
  ui.Advance(3.0F, state);
  Expect(drawn().second < 1.0F, "one slow frame swallows the movement");
  pass(0.2F);
  Expect(drawn().second == 1.0F, "the menu never comes in whole");
  // A tab turns at once for the controls; the picture follows.
  Pad pad;
  (void)ui.Update(pad, state);
  const auto before = ui.CurrentTab();
  pad.R = true;
  (void)ui.Update(pad, state);
  Expect(ui.CurrentTab() != before, "the tab waits for its movement");
  for (int frame = 0; frame < 60; ++frame) {
    ui.Advance(1.0F / 240.0F, state);
    Expect(drawn().first != 0U, "a frame without a menu");
  }
  ui.Close();
  Expect(ui.Current() == Screen::None && ui.Drawn() == Screen::Pause, "closing cuts the menu off");
  pass(0.05F);
  Expect(drawn().second < 1.0F, "closing does not fade");
  pass(0.1F);
  Expect(ui.Drawn() == Screen::None && drawn().first == 0U, "a closed menu stays");
  // One that is opened again while it fades comes back.
  ui.OpenItemBar(state);
  pass(0.1F);
  ui.Close();
  pass(0.05F);
  ui.OpenItemBar(state);
  pass(0.1F);
  Expect(ui.Drawn() == Screen::ItemBar && drawn().second > 0.5F, "opened again it does not come back");
}

void TestCinematicSkip() {
  using Key = CinematicSkip::Key;
  const Cinematic scene{.Running = true}, play{.InPlay = true}, between{};
  const auto wait = [](CinematicSkip &skip, float seconds) {
    for (; seconds > 0.0F; seconds -= 0.02F) skip.Advance(0.02F);
  };
  const auto skipping = [&] {
    CinematicSkip skip;
    (void)skip.Refresh(scene, Key::Menu);
    wait(skip, 0.5F);
    (void)skip.Refresh(scene, Key::PutAway);
    wait(skip, 0.5F);
    Expect(skip.Hidden(), "a second press does not skip");
    return skip;
  };
  {
    CinematicSkip skip;
    Expect(!skip.Refresh(play, Key::PutAway).TakesKeys && !skip.Refresh(play, Key::PutAway).TakesKeys && !skip.Skipping(),
           "Y puts away as ever in play");
    Expect(skip.Refresh(scene, Key::Menu).TakesKeys && !skip.Skipping(), "one press skips");
    wait(skip, 0.5F);
    Expect(skip.Drawn() && skip.Asked() == Key::Menu, "no notice");
    std::vector<oot3d::ui::UiPrimitive> drawn;
    skip.Append(drawn, "A", 240.0F * 16.0F / 9.0F, 240.0F);
    Expect(!drawn.empty(), "the notice draws nothing");
    for (const auto &primitive : drawn)
      Expect(primitive.destination.x > 213.0F && primitive.destination.x + primitive.destination.width <= 427.0F &&
                 primitive.destination.y > 180.0F && primitive.destination.y + primitive.destination.height <= 240.0F,
             "the notice is not at the lower right");
    // Left alone it goes, and the next press asks again.
    wait(skip, 5.0F);
    Expect(!skip.Drawn(), "the notice stays");
    (void)skip.Refresh(scene, Key::PutAway);
    Expect(!skip.Skipping() && skip.Asked() == Key::PutAway, "an old notice counts");
    // The scene's end takes the notice along.
    (void)skip.Refresh(play, Key::None);
    (void)skip.Refresh(scene, Key::PutAway);
    Expect(!skip.Skipping(), "a notice of another scene counts");
  }
  {
    auto skip = skipping();
    // Texts are turned by presses, not by a held button.
    int turned = 0;
    bool held = false;
    for (int refresh = 0; refresh < 80; ++refresh) {
      const bool now = skip.Refresh({.Running = true, .Talks = true}, Key::None).TurnsText;
      turned += now && !held ? 1 : 0;
      held = now;
    }
    Expect(turned == 10, "texts are not turned");
    // On through a change of place, until Link is the player's again.
    for (int refresh = 0; refresh < 300; ++refresh) Expect(!skip.Refresh(between, Key::None).TurnsText && skip.Skipping(), "stops between two scenes");
    (void)skip.Refresh(scene, Key::None);
    for (int refresh = 0; refresh < 7; ++refresh) (void)skip.Refresh(play, Key::None);
    Expect(skip.Skipping(), "stops at the first moment of play");
    (void)skip.Refresh(play, Key::None);
    Expect(!skip.Skipping() && !skip.Hidden() && skip.Drawn(), "does not end in play");
    wait(skip, 0.6F);
    Expect(!skip.Drawn(), "the black stays");
  }
  {
    // Pressed again and again: the skip goes on, and what comes late neither
    // opens the menu nor puts anything away.
    auto skip = skipping();
    for (int refresh = 0; refresh < 50; ++refresh)
      Expect(skip.Refresh(scene, refresh % 5 == 0 ? Key::Menu : Key::None).TakesKeys && skip.Skipping(), "a press stops the skip");
    for (int refresh = 0; refresh < 8; ++refresh) (void)skip.Refresh(play, Key::None);
    Expect(!skip.Skipping() && skip.Refresh(play, Key::Menu).TakesKeys, "a late press reaches the game");
    for (int refresh = 0; refresh < 60; ++refresh) (void)skip.Refresh(play, Key::None);
    Expect(!skip.Refresh(play, Key::Menu).TakesKeys, "the menu stays shut");
  }
  for (const Cinematic &end : {Cinematic{.Running = true, .Asks = true, .Talks = true}, Cinematic{.Title = true}}) {
    auto skip = skipping();
    (void)skip.Refresh(end, Key::None);
    Expect(!skip.Skipping(), "goes on where the player is needed");
  }
  {
    auto skip = skipping();
    for (int refresh = 0; refresh < 900; ++refresh) (void)skip.Refresh(between, Key::None);
    Expect(!skip.Skipping(), "waits for ever in the dark");
    auto stuck = skipping();
    for (int refresh = 0; refresh < 601; ++refresh) (void)stuck.Refresh({.Running = true, .Talks = true, .Moment = 5U}, Key::None);
    Expect(!stuck.Skipping(), "a text that wants more than A holds it for ever");
  }
}

} // namespace

int main() {
  try {
    TestItemBar();
    TestGearBar();
    TestItemPage();
    TestAdultBow();
    TestSongSheet();
    TestPause();
    TestDrawing();
    TestMotion();
    TestCinematicSkip();
    TestItemModels();
  } catch (const std::exception &error) {
    std::cerr << "play ui tests failed: " << error.what() << '\n';
    return 1;
  }
  std::cout << "play ui tests passed\n";
  return 0;
}
