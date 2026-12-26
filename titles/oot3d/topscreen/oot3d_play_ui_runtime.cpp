#include "oot3d_play_ui_runtime.h"

#include "oot3d_dev_free_camera.h"
#include "oot3d_menu_draw.h"
#include "oot3d_native_a32_process.h"
#include "oot3d_top_screen_gameplay_action_consumer.h"
#include "oot3d_top_screen_ocarina.h"
#include "oot3d_ui/ui_pause_atlas_regions.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstring>
#include <span>

namespace Oot3dNativeGame {
namespace {

using Button = NativeA32HidButton;
using Play::Cue;
using Play::kNoItem;

constexpr std::uint32_t kSave = 0x00587958U;
constexpr std::uint32_t kButtonItems = kSave + 0x80U; // B, Y, X, I, II
constexpr std::uint32_t kButtonSlots = kSave + 0x85U; // Y, X, I, II
// The item page of each age, and the places it has for boots.
constexpr std::uint32_t kChildPage = kSave + 0x138AU, kAdultPage = kSave + 0x13A2U;
constexpr std::uint8_t kIronBootsSlot = 0x18U, kHoverBootsSlot = 0x19U;
constexpr std::uint32_t kActionOwner = 0x0042B884U; // the copies of A's ring and word
constexpr std::uint32_t kInventory = kSave + 0x8CU;
constexpr std::uint32_t kItemAge = 0x00506C58U;
// Audio_SetVolumeScaleFade(player, layer, volume 0..127, frames) and its table:
// four sequence players of five layers {now, target, step, frames left}. The
// game itself fades layers 0 to 3 only.
constexpr std::uint32_t kFadePlayerVolume = 0x00355FACU;
constexpr std::uint32_t kPlayerVolumes = 0x005AF460U;
constexpr std::uint32_t kFreeVolumeLayer = 4U;
constexpr std::uint32_t kPauseController = 0x0050AF68U;
constexpr std::uint32_t kMapPage = 0x00506CE8U;
constexpr std::uint32_t kPlayPointer = 0x005043E0U;
constexpr std::uint32_t kPlayPlayer = 0x20ACU;
constexpr std::uint32_t kActionOfA = 0x004FC694U; // -1 none, 1 Check, 0x13 Put Away
// Attack: a leap at an enemy; without one, while he runs, the roll.
// Jump: the hops beside and away from a target.
constexpr std::uint32_t kNoAction = 0xFFFFU, kAttack = 0U, kHop = 5U, kPutAway = 0x13U;
constexpr std::uint32_t kFloorMotion = 0x0053A07CU; // speed scale at +0x2C, floor type at +0x28
constexpr std::uint32_t kPlayerRoll = 0x00349514U; // (player, play)
constexpr std::uint32_t kPlayerJump = 0x0034B3DCU; // (player, animation, play, voice; s0 up)
// The world stands still while this halfword is not zero: actors stop, and
// the music, the camera and the interface go on.
constexpr std::uint32_t kWorldOwner = 0x0051B2F4U;
constexpr std::uint32_t kWorldHeld = 0x764U;
constexpr std::uint16_t kOurHold = 0x4D5AU;

// In the order of the game's song page: column + 4 x row.
constexpr std::array<std::uint32_t, Play::kSongCount> kSongQuestBits{0x1000, 0x8000, 0x40, 0x200, 0x2000, 0x10000,
                                                                     0x80, 0x400, 0x4000, 0x20000, 0x100, 0x800};
constexpr std::array<std::uint16_t, Play::kSongCount> kSongMessages{0x9AD, 0x9B0, 0x9B3, 0x9B6, 0x9AE, 0x9B1,
                                                                    0x9B4, 0x9B7, 0x9AF, 0x9B2, 0x9B5, 0x9B8};
constexpr std::array<const char *, Play::kSongCount> kSongNotes{"342342", "214214", "043232", "010210", "432432", "201201",
                                                                "10102121", "3220321", "123123", "014014", "01223", "424234"};

bool ReadVector(NativeA32Memory &memory, std::uint32_t address, std::array<float, 3> *value) {
  for (std::uint32_t axis = 0; axis < 3U; ++axis) {
    std::uint32_t bits = 0U;
    if (!memory.Read32(address + axis * 4U, &bits)) return false;
    std::memcpy(&(*value)[axis], &bits, sizeof(bits));
  }
  return true;
}

// Holds or lets go of the world. A hold of ours that a save state brought
// back is let go of as well; the game's own holds stay.
void HoldWorld(NativeA32Memory &memory, bool hold) {
  std::uint32_t owner = 0U;
  std::uint16_t held = 0U;
  if (!memory.Read32(kWorldOwner, &owner) || owner == 0U || !memory.IsMapped(owner + kWorldHeld, 2U) ||
      !memory.Read16(owner + kWorldHeld, &held))
    return;
  if (hold ? held == 0U : held == kOurHold) memory.Write16(owner + kWorldHeld, hold ? kOurHold : 0U);
}

// In the player's hands: the play state, its player, no cutscene.
bool ReadPlayer(NativeA32Memory &memory, std::uint32_t *play, std::uint32_t *player) {
  std::uint8_t type = 0U, subtype = 0U, cutscene = 0U;
  std::uint32_t controller = 0U;
  std::uint16_t health = 0U;
  return memory.Read32(kPauseController, &controller) && controller == 2U && memory.Read32(kPlayPointer, play) && *play != 0U &&
         memory.IsMapped(*play, kPlayPlayer + 4U) && memory.Read8(*play + 0x100U, &type) && type == 3U &&
         memory.Read8(*play + 0x101U, &subtype) && subtype == 2U && memory.Read32(*play + kPlayPlayer, player) && *player != 0U &&
         memory.IsMapped(*player, 0x1730U) && memory.Read8(*player + 0x12BCU, &cutscene) && cutscene == 0U &&
         memory.Read16(kSave + 0x44U, &health) && health != 0U;
}

// The background music (the main player and the second one) sinks while the
// pause menu is open. The table itself says what is set, so a loaded state or
// a new song, which resets its player's layers, is put right too.
bool SetMusicLow(NativeA32Process &process, bool low, std::uint32_t returnAddress, std::string *error) {
  constexpr std::uint32_t kLowVolume = 76U, kFull = 127U, kFadeFrames = 12U;
  for (const std::uint32_t player : {0U, 3U}) {
    std::uint32_t bits = 0U;
    if (!process.Memory().Read32(kPlayerVolumes + (player * 5U + kFreeVolumeLayer) * 16U + 4U, &bits)) return true;
    const float target = std::bit_cast<float>(bits);
    if (low == (target < 0.99F)) continue;
    const std::array<std::uint32_t, 4> fade{player, kFreeVolumeLayer, low ? kLowVolume : kFull, kFadeFrames};
    if (!process.InvokeFunction(kFadePlayerVolume, fade, returnAddress, error)) return false;
  }
  return true;
}

// Link and what may be asked of him now.
struct Footing {
  bool Free = false;      // standing, walking or running, with his hands free
  bool OnFoot = false;    // could be free in a moment: a swing, a landing
  bool Fighting = false;  // an enemy in sight: the game's own A leaps at it
  bool Guarding = false;  // a target held or the shield up
  bool Aiming = false;    // looking through his eyes
  float Speed = 0.0F;
};

bool ReadFooting(NativeA32Memory &memory, std::uint32_t player, Footing *footing) {
  // The actions from which the game itself lets Link roll.
  constexpr std::array<std::uint32_t, 5> kFreeActions{0x004B8D8CU, 0x004B901CU, 0x004B9E04U, 0x004BA378U, 0x004BA538U};
  // The same with a target: standing and stepping to every side.
  constexpr std::array<std::uint32_t, 4> kTargetActions{0x00488B60U, 0x004A27BCU, 0x004B93ECU, 0x004B9920U};
  // Changing area, dead, held, in water, on a horse, a ladder or a ledge, or
  // with something in his arms; and what the game's roll itself refuses.
  constexpr std::uint32_t kBusy = 0x3CA06CE1U;
  constexpr std::uint32_t kForNow = 0x00001100U; // taking an item in hand, a charged swing
  constexpr std::uint32_t kEnemy = 0x10U, kGuarding = 0x00438010U, kAiming = 0x00100000U;
  std::uint32_t action = 0U, state = 0U, speed = 0U, floor = 0U;
  std::uint16_t ground = 0U;
  if (!memory.IsMapped(player, 0x2240U) || !memory.Read32(player + 0x1708U, &action) || !memory.Read32(player + 0x1710U, &state) ||
      !memory.Read32(player + 0x221CU, &speed) || !memory.Read16(player + 0x90U, &ground) ||
      !memory.Read32(kFloorMotion + 0x28U, &floor))
    return false;
  footing->Fighting = (state & kEnemy) != 0U;
  footing->Guarding = (state & kGuarding) != 0U;
  footing->Aiming = (state & kAiming) != 0U;
  footing->OnFoot = (state & (kBusy | kAiming)) == 0U && floor != 7U;
  footing->Free = footing->OnFoot && (state & kForNow) == 0U && (ground & 1U) != 0U &&
                  (std::find(kFreeActions.begin(), kFreeActions.end(), action) != kFreeActions.end() ||
                   std::find(kTargetActions.begin(), kTargetActions.end(), action) != kTargetActions.end());
  footing->Speed = std::bit_cast<float>(speed);
  return true;
}

// The jump the game makes for Link where the ground ends, wherever he stands.
bool Jump(NativeA32Process &process, std::uint32_t play, std::uint32_t player, float speed, std::uint32_t returnAddress,
          std::string *error) {
  auto state = process.PrimaryThreadState();
  state.r[0] = player;
  state.r[1] = speed > 4.0F ? 107U : 149U;
  state.r[2] = play;
  state.r[3] = 0x010004FFU;
  state.vfp[0] = std::bit_cast<std::uint32_t>(speed > 4.0F ? 7.5F : 6.5F);
  if (!process.InvokeFunctionWithState(kPlayerJump, state, returnAddress, error)) return false;
  return process.Memory().Write16(player + 0x2238U, 1U);
}

// What the game asks before START opens its own pages.
bool PauseAllowed(NativeA32Process &process, std::uint32_t play, std::uint32_t returnAddress, bool *allowed, std::string *error) {
  constexpr std::array<std::uint32_t, 0> none{};
  const std::array<std::uint32_t, 2> scene{play, 3U};
  std::uint32_t transition = 0U, blocked = 0U;
  if (!process.InvokeFunctionWithResult(0x002F43E8U, none, returnAddress, &transition, error) ||
      !process.InvokeFunctionWithResult(0x00374BE8U, scene, returnAddress, &blocked, error))
    return false;
  *allowed = transition == 0U && blocked == 0U;
  return true;
}

// The gear a direction of the cross changes: sword, shield, tunic or boots.
std::optional<std::uint8_t> GearOf(TopScreenDpadAction action) {
  switch (action) {
  case TopScreenDpadAction::SwordToggle: return std::uint8_t{0U};
  case TopScreenDpadAction::ShieldToggle: return std::uint8_t{1U};
  case TopScreenDpadAction::TunicToggle: return std::uint8_t{2U};
  case TopScreenDpadAction::IronBoots:
  case TopScreenDpadAction::HoverBoots:
  case TopScreenDpadAction::AllBootsToggle: return std::uint8_t{3U};
  default: return std::nullopt;
  }
}

std::uint32_t CueSound(Cue cue) {
  switch (cue) {
  case Cue::Move: return 0x0100048EU;
  case Cue::Accept: return 0x0100048DU;
  case Cue::Refuse: return 0x01000497U;
  case Cue::Close: return 0x0100048FU;
  default: return 0U;
  }
}

} // namespace

bool ReadPlaySnapshot(NativeA32Memory &memory, Play::Snapshot *snapshot) {
  *snapshot = {};
  std::uint32_t age = 0U;
  std::uint16_t tokens = 0U, rupees = 0U;
  bool ok = memory.Read32(kSave + 4U, &age) && memory.Read16(kSave + 0x8AU, &snapshot->EquippedGear) &&
            memory.Read16(kInventory + 0x2AU, &snapshot->OwnedGear) && memory.Read32(kInventory + 0x2CU, &snapshot->Upgrades) &&
            memory.Read16(kSave + 0x48U, &rupees) &&
            memory.Read32(kInventory + 0x30U, &snapshot->Quest) && memory.Read16(kInventory + 0x5CU, &tokens) &&
            memory.Read8(kButtonItems, &snapshot->ButtonB) && memory.Read8(kButtonItems + 3U, &snapshot->HeldItem) && memory.Read8(kButtonSlots + 2U, &snapshot->HeldSlot);
  for (std::uint32_t slot = 0; slot < snapshot->Items.size(); ++slot) ok = ok && memory.Read8(kInventory + slot, &snapshot->Items[slot]);
  for (std::uint32_t slot = 0; slot < snapshot->Ammo.size(); ++slot) ok = ok && memory.Read8(kInventory + 0x1AU + slot, &snapshot->Ammo[slot]);
  for (std::uint32_t item = 0; item < snapshot->ItemAge.size(); ++item) ok = ok && memory.Read8(kItemAge + item, &snapshot->ItemAge[item]);
  if (!ok) return false;
  snapshot->Rupees = static_cast<std::int16_t>(rupees);
  snapshot->Child = age != 0U;
  snapshot->GoldSkulltulas = static_cast<std::int16_t>(tokens);
  snapshot->GiantsKnife = (snapshot->OwnedGear & 8U) != 0U;
  for (std::size_t song = 0; song < Play::kSongCount; ++song) {
    snapshot->Songs[song].Learned = (snapshot->Quest & kSongQuestBits[song]) != 0U;
    for (const char *note = kSongNotes[song]; *note != '\0'; ++note)
      snapshot->Songs[song].Notes.push_back(static_cast<std::uint8_t>(*note - '0'));
  }
  return true;
}

bool HoldPlayItem(NativeA32Memory &memory, const Play::HoldItem &hold) {
  std::uint32_t age = 0U;
  std::uint16_t gear = 0U;
  if (!memory.Read32(kSave + 4U, &age) || !memory.Read16(kInventory + 0x2AU, &gear)) return false;
  const std::uint32_t at = age != 0U ? kChildPage : kAdultPage;
  if (!memory.IsWritable(kButtonItems, 9U) || !memory.IsWritable(at, 24U)) return false;
  Play::ItemPage page{};
  for (std::uint32_t place = 0; place < page.size(); ++place)
    if (!memory.Read8(at + place, &page[place])) return false;
  Play::PutOnItemButton(page, hold.Slot);
  for (std::uint32_t place = 0; place < page.size(); ++place) memory.Write8(at + place, page[place]);
  for (std::uint32_t button = 0; button < Play::kPageButtons.size(); ++button) {
    const auto slot = page[Play::kPageButtons[button]];
    std::uint8_t item = kNoItem;
    if (button == 2U) item = hold.Item;
    else if (slot < Play::kInventorySlots) (void)memory.Read8(kInventory + slot, &item);
    else if (slot == kIronBootsSlot && (gear & 0x2000U) != 0U) item = 0x45U;
    else if (slot == kHoverBootsSlot && (gear & 0x4000U) != 0U) item = 0x46U;
    if (!memory.Write8(kButtonItems + 1U + button, item) ||
        !memory.Write8(kButtonSlots + button, item == kNoItem ? kNoItem : slot))
      return false;
  }
  return true;
}

void PlayTexts::Load(std::vector<std::uint8_t> file, std::uint8_t systemLanguage) {
  // The nine texts of a message: Japanese, American and European English,
  // German, European and American French, Spanish twice, Italian.
  constexpr std::array<std::uint32_t, 6> kColumn{0, 2, 4, 3, 8, 6};
  mFile = std::move(file);
  mMessages.clear();
  mAnswers.clear();
  const auto word = [&](std::size_t at) {
    std::uint32_t value = 0U;
    if (at + 4U <= mFile.size()) std::memcpy(&value, mFile.data() + at, 4U);
    return value;
  };
  const auto column = systemLanguage < kColumn.size() ? kColumn[systemLanguage] : kColumn[1];
  const std::size_t count = word(8U);
  for (std::size_t index = 0; index < count && 16U + (index + 1U) * 96U <= mFile.size(); ++index) {
    const std::size_t entry = 16U + index * 96U;
    const Place place{word(entry + 16U + column * 8U), word(entry + 20U + column * 8U)};
    if (place.Size != 0U && place.Offset <= mFile.size() && place.Size <= mFile.size() - place.Offset) mMessages[word(entry)] = place;
  }
}

Play::ItemText PlayTexts::Read(std::uint32_t message) const {
  Play::ItemText text;
  const auto found = mMessages.find(message);
  if (found == mMessages.end()) return text;
  bool name = true;
  const auto end = found->second.Offset + found->second.Size;
  for (std::size_t at = found->second.Offset; at < end;) {
    const auto byte = mFile[at];
    if (byte != 0x7FU) {
      if (byte == 0U) break;
      (name ? text.Name : text.Description) += static_cast<char>(byte);
      ++at;
      continue;
    }
    const std::uint8_t code = at + 1U < end ? mFile[at + 1U] : 0U;
    if (code == 0U) break;
    if (code == 0x1CU || code == 0x01U) { // a new line; the first ends the name
      if (!name && !text.Description.empty() && text.Description.back() != ' ') text.Description += ' ';
      name = false;
    }
    at += code == 0x1DU || code == 0x02U || code == 0x06U ? 3U : 2U;
  }
  return text;
}

const std::vector<std::string> &PlayTexts::Answers(std::uint16_t message) const {
  const auto [known, fresh] = mAnswers.try_emplace(message);
  auto &answers = known->second;
  const auto found = mMessages.find(message);
  if (!fresh || found == mMessages.end()) return answers;
  // 7F 1A or 7F 1B and the messages each answer leads to; then a line for each.
  std::size_t count = 0U;
  const auto end = found->second.Offset + found->second.Size;
  for (std::size_t at = found->second.Offset; at < end && answers.size() <= count;) {
    if (mFile[at] == 0U) break;
    if (mFile[at] != 0x7FU) {
      if (count != 0U) answers.back() += static_cast<char>(mFile[at]);
      ++at;
      continue;
    }
    const std::uint8_t code = at + 1U < end ? mFile[at + 1U] : 0U;
    if (code == 0U) break;
    if (code == 0x1AU || code == 0x1BU) {
      count = code == 0x1AU ? 2U : 3U;
      answers.assign(1U, {});
      at += 2U + count * 2U;
      continue;
    }
    if (code == 0x1CU && count != 0U && !answers.back().empty()) answers.emplace_back();
    at += code == 0x1DU || code == 0x02U || code == 0x06U ? 3U : 2U;
  }
  std::erase_if(answers, [](const std::string &answer) { return answer.empty(); });
  if (answers.size() != count) answers.clear();
  return answers;
}

Play::ItemText PlayTexts::Item(std::uint8_t item) const {
  auto text = Read(0x700U + item);
  // The game has no message for the boots Link always has.
  if (item == 0x44U && text.Name.empty()) text.Name = "Kokiri Boots";
  return text;
}
std::string PlayTexts::Song(std::uint8_t song) const { return song < kSongMessages.size() ? Read(kSongMessages[song]).Name : std::string{}; }

bool PlayUiRuntime::Update(NativeA32Process &process, const TopScreenUiConfig &config, NativeA32InputFrame &frame,
                           bool &startPressed, DevFreeCamera &camera, std::uint32_t returnAddress, Outcome *outcome,
                           std::string *error) {
  *outcome = {};
  auto &memory = process.Memory();
  const auto mask = [](Button button) { return NativeA32HidButtonMask(button); };
  const auto close = [&] {
    mUi.Close();
    if (mOwnsCamera) camera.SetActive(false);
    mOwnsCamera = false;
  };
  // Held until the game's own save or map page is up: those lower it themselves.
  std::uint32_t pauseController = 2U;
  (void)memory.Read32(kPauseController, &pauseController);
  if (pauseController == 0U) mPageFollows = std::min(mPageFollows, 30U); // 2 in play, 0 once a page comes up
  if (mPageFollows != 0U) --mPageFollows;
  if (config.ModernControls || mMusicLow) {
    mMusicLow = config.ModernControls && (mUi.Current() == Play::Screen::Pause || mPageFollows != 0U);
    if (!SetMusicLow(process, mMusicLow, returnAddress, error)) return false;
  }
  auto &buttons = frame.Hid.Buttons;
  const std::uint32_t raw = buttons;
  const bool rawZl = ThreeDsRecomp::Input::IsButtonHeld(frame, ThreeDsRecomp::Input::Button::Zl);
  const bool rawZr = ThreeDsRecomp::Input::IsButtonHeld(frame, ThreeDsRecomp::Input::Button::Zr);
  const std::uint32_t pressed = raw & ~mPreviousButtons;
  const bool pressedZl = rawZl && !mPreviousZl;
  mPreviousButtons = raw;
  mPreviousZl = rawZl;
  mPlayingOcarina = false;

  std::uint32_t play = 0U, player = 0U;
  TopScreenTouchSituation situation = TopScreenTouchSituation::Menu;
  const bool inPlay = config.ModernControls && ReadPlaySnapshot(memory, &mState) && ReadPlayer(memory, &play, &player) &&
                      ReadTopScreenTouchSituation(memory, false, &situation);
  TopScreenOcarinaState ocarina;
  const bool freeOcarina = config.ModernControls && ReadTopScreenOcarinaState(memory, &ocarina) && ocarina.Active && ocarina.Page == 12U;
  std::uint32_t actionWord = 0U;
  (void)memory.Read32(kActionOfA, &actionWord);
  const std::uint32_t action = actionWord & 0xFFFFU;
  mState.HasState = HasState;
  const bool gameplay = inPlay && situation == TopScreenTouchSituation::Gameplay;
  if (!config.ModernControls || !(gameplay || freeOcarina) ||
      (mUi.Current() == Play::Screen::SongSheet) != (mUi.Current() != Play::Screen::None && freeOcarina))
    close();

  // What was held as a screen closed counts again once it is let go of.
  mReleaseButtons &= raw;
  mReleaseZl = mReleaseZl && rawZl;
  mReleaseZr = mReleaseZr && rawZr;
  // The map stands alone: L and R do not turn to the console's other pages,
  // and its tabs, off the picture, take no touches.
  std::uint32_t map = 0U;
  if (config.ModernControls && !gameplay && memory.Read32(kMapPage, &map) && map != 0U) {
    buttons &= ~(mask(Button::L) | mask(Button::R));
    frame.Hid.TouchPressed = false;
  }

  // B gives the last answer, pressed anew once the question has stood there.
  constexpr std::uint32_t kQuestionStands = 10U;
  mQuestionAge = Question && config.ModernControls ? mQuestionAge + 1U : 0U;
  if (const auto answers = Question ? Texts.Answers(Question->Message).size() : 0U; mQuestionAge != 0U && answers != 0U) {
    if (mQuestionAge > kQuestionStands && (pressed & mask(Button::B)) != 0U &&
        MessageLayout::Select(memory, static_cast<std::uint32_t>(answers - 1U)))
      mAnswer = 3U;
    buttons &= ~mask(Button::B);
  }
  if (mAnswer != 0U && --mAnswer < 2U) buttons |= mask(Button::A);

  if (mUi.Current() == Play::Screen::None) {
    buttons &= ~mReleaseButtons;
    if (mReleaseZl) ThreeDsRecomp::Input::SetButtonHeld(frame, ThreeDsRecomp::Input::Button::Zl, false);
    if (mReleaseZr) ThreeDsRecomp::Input::SetButtonHeld(frame, ThreeDsRecomp::Input::Button::Zr, false);
    if (freeOcarina) {
      mPlayingOcarina = true;
      if (pressedZl) mUi.OpenSongSheet(mState);
    } else if (gameplay) {
      ++mInPlay;
      // Nothing on the button yet: what another one held moves to it.
      if (mState.HeldItem == kNoItem) {
        for (const std::uint32_t other : {0U, 1U, 3U}) {
          Play::HoldItem hold;
          if (memory.Read8(kButtonItems + 1U + other, &hold.Item) && memory.Read8(kButtonSlots + other, &hold.Slot) &&
              hold.Item != kNoItem && hold.Slot < Play::kInventorySlots) {
            if (HoldPlayItem(memory, hold)) mState.HeldItem = hold.Item, mState.HeldSlot = hold.Slot;
            break;
          }
        }
      }
      // Boots are the cross's: a save whose item page has them on this button
      // gets the item before, or the first there is.
      if (mState.HeldSlot == kIronBootsSlot || mState.HeldSlot == kHoverBootsSlot) {
        auto instead = mUi.PreviousItem(mState);
        if (const auto items = Play::HoldableItems(mState); !instead && !items.empty())
          instead = Play::HoldItem{items.front().Item, items.front().Slot};
        if (instead && HoldPlayItem(memory, *instead)) mState.HeldItem = instead->Item, mState.HeldSlot = instead->Slot;
      }
      // A new area puts the plain bow back: the chosen element returns.
      constexpr std::array<std::uint8_t, 3> kElementSlots{4U, 10U, 16U};
      if (mState.HeldSlot != 3U) mElementBow = 0U;
      else if (mState.HeldItem >= 0x38U && mState.HeldItem <= 0x3AU) mElementBow = mState.HeldItem;
      else if (mElementBow != 0U && mState.Items[kElementSlots[mElementBow - 0x38U]] != kNoItem &&
               memory.Write8(kButtonItems + 3U, mElementBow))
        mState.HeldItem = mElementBow;
      mUi.NoteHeldItem(mState.HeldItem, mState);
      constexpr std::uint32_t kTap = 10U;
      // A direction that changes gear: a short press is the game's, a long one
      // opens the row to choose from.
      std::optional<std::uint8_t> chooseGear;
      std::uint32_t arrow = 0U;
      std::uint8_t arrowGear = 0U;
      const auto &cross = mState.Child ? config.ChildDpad : config.AdultDpad;
      constexpr std::array<Button, 4> kCross{Button::DpadUp, Button::DpadDown, Button::DpadLeft, Button::DpadRight};
      for (std::size_t way = 0; way < kCross.size(); ++way)
        if (const auto gear = GearOf(cross[way]); gear && (buttons & mask(kCross[way])) != 0U) {
          buttons &= ~mask(kCross[way]);
          arrow = mask(kCross[way]), arrowGear = *gear;
        }
      if (arrow != mArrow) {
        if (mArrow != 0U && mArrowHeld < kTap) mArrowTap = mArrow, mArrowTapLeft = 4U;
        mArrow = arrow, mArrowHeld = 0U;
      }
      if (mArrow != 0U && ++mArrowHeld == kTap) chooseGear = arrowGear;
      if (mArrowTapLeft != 0U) --mArrowTapLeft, buttons |= mArrowTap;
      const bool change = (buttons & (mask(Button::L) | mask(Button::R))) != 0U;
      const bool tapped = !change && mChangeHeld != 0U && mChangeHeld < kTap;
      mChangeHeld = change ? mChangeHeld + 1U : 0U;
      if (chooseGear && !startPressed) {
        bool allowed = false;
        if (!PauseAllowed(process, play, returnAddress, &allowed, error)) return false;
        if (allowed && mUi.OpenGearBar(*chooseGear, mState) && !PlayTopScreenUiSound(process, 0x01000498U, returnAddress, error))
          return false;
      } else if (startPressed || mChangeHeld == kTap) {
        bool allowed = false;
        if (!PauseAllowed(process, play, returnAddress, &allowed, error)) return false;
        if (allowed && startPressed) {
          mUi.OpenPause();
          mTurn = 0.0F;
          if (!PlayTopScreenUiSound(process, 0x01000498U, returnAddress, error)) return false;
        } else if (allowed && !Play::HoldableItems(mState).empty()) {
          mUi.OpenItemBar(mState);
          if (!PlayTopScreenUiSound(process, 0x01000498U, returnAddress, error)) return false;
        }
        startPressed = false;
      } else if (tapped) {
        if (const auto previous = mUi.PreviousItem(mState)) {
          mElementBow = 0U;
          if (!HoldPlayItem(memory, *previous) || !PlayTopScreenUiSound(process, CueSound(Cue::Accept), returnAddress, error)) return false;
        }
      }
      // SELECT: the map, unless the player chose something else for it.
      if ((pressed & buttons & mask(Button::Select)) != 0U && config.SelectAction == TopScreenSelectAction::SaveScreen) {
        outcome->Run = Play::Command::Map;
        mPageFollows = 60U;
        buttons &= ~mask(Button::Select);
      }
      if (mUi.Current() == Play::Screen::None) {
        // ZL targets (the console's L) and raises the shield (its R), X swings
        // the sword (B). B does what the word says (A) and rolls without one, Y
        // puts away. A jumps where Link is free to; anywhere else A stays the console's: strokes,
        // spurs, the hops around a target.
        Footing footing;
        if (!ReadFooting(memory, player, &footing)) return false;
        const bool forB = action != kNoAction && action != kAttack && action != kHop && action != kPutAway;
        mWordKey = forB ? WordKey::B : action == kPutAway ? WordKey::Y : action == kHop || footing.Fighting ? WordKey::A : WordKey::None;
        constexpr std::uint32_t kPatience = 8U, kSettle = 6U, kShieldAfter = 4U, kShieldDown = 12U;
        const std::uint32_t fresh = mInPlay > kSettle ? pressed & buttons : 0U;
        // With a target or the shield up there is no jump by hand; the game's
        // own hops around a target and its leap at an enemy stay.
        const bool guarding = footing.Guarding || ThreeDsRecomp::Input::IsButtonHeld(frame, ThreeDsRecomp::Input::Button::Zl);
        const bool roll = (fresh & mask(Button::B)) != 0U && !forB;
        const bool jump = (fresh & mask(Button::A)) != 0U && !guarding;
        mMoveButtons &= raw;
        if (footing.OnFoot && (jump || roll) && (roll || footing.Free || !forB)) {
          mMoveAsked = kPatience, mAskedRoll = roll;
          mMoveButtons |= mask(roll ? Button::B : Button::A);
        }
        // Held, B rolls as soon as Link can and runs on from there: the dash
        // after a roll (roll_dash) reads the console's A.
        const bool held = (mMoveButtons & mask(Button::B)) != 0U;
        mSprint = mSprint && held;
        if (held && !mSprint && mAskedRoll && footing.OnFoot) mMoveAsked = kPatience;
        if (mMoveAsked != 0U) {
          --mMoveAsked;
          if (!footing.OnFoot) mMoveAsked = 0U;
          else if (guarding && !mAskedRoll) mMoveAsked = 0U;
          else if (footing.Free) {
            mMoveAsked = 0U;
            const std::array<std::uint32_t, 2> link{player, play};
            if (mAskedRoll ? !process.InvokeFunction(kPlayerRoll, link, returnAddress, error)
                           : !Jump(process, play, player, footing.Speed, returnAddress, error))
              return false;
            if (mAskedRoll) mSprint = held;
          }
        }
        // From behind the shield the arm is lowered first and swings then.
        constexpr std::uint32_t kLowering = 5U, kSwing = 6U;
        const bool drawn = (buttons & mask(Button::X)) != 0U;
        if ((pressed & buttons & mask(Button::X)) != 0U && mTargetHeld > kShieldAfter && mShieldDown == 0U) mStrike = kLowering + kSwing;
        const bool lowering = mStrike > kSwing;
        const bool strike = !lowering && (drawn || mStrike != 0U);
        if (mStrike != 0U) --mStrike;
        mDoes = (raw & mask(Button::B)) != 0U && (mDoes || (forB && (fresh & mask(Button::B)) != 0U));
        const bool putAway = action == kPutAway && (buttons & mask(Button::Y)) != 0U;
        const bool leave = footing.Aiming && !mDoes && (buttons & ~mMoveButtons & mask(Button::B)) != 0U;
        const bool still = guarding && footing.OnFoot && !footing.Fighting && action != kHop;
        const bool own = !still && (buttons & ~mMoveButtons & mask(Button::A)) != 0U;
        const bool target = ThreeDsRecomp::Input::IsButtonHeld(frame, ThreeDsRecomp::Input::Button::Zl);
        mTargetHeld = target ? mTargetHeld + 1U : 0U;
        buttons &= ~(mask(Button::A) | mask(Button::B) | mask(Button::L) | mask(Button::R) | mask(Button::X) | mask(Button::Y));
        if (own || mDoes || putAway || mSprint) buttons |= mask(Button::A);
        if (strike || leave) buttons |= mask(Button::B);
        if (target) buttons |= mask(Button::L);
        // The shield alone would make him crouch, so the target comes first; a
        // swing or an item needs the arm.
        // The child hides under the Hylian shield and cannot walk with it: it
        // comes up while he stands still.
        const bool hides = mState.Child && ((mState.EquippedGear >> 4U) & 0xFU) == 2U;
        const bool stirs = std::hypot(static_cast<float>(frame.Hid.CirclePadX), static_cast<float>(frame.Hid.CirclePadY)) >
                               0.2F * static_cast<float>(ThreeDsRecomp::Input::kNativeStickMaximum) ||
                           jump || roll || mMoveAsked != 0U;
        if (strike || lowering || (hides && stirs) || footing.Aiming || ThreeDsRecomp::Input::IsButtonHeld(frame, ThreeDsRecomp::Input::Button::Zr)) mShieldDown = kShieldDown;
        else if (mShieldDown != 0U) --mShieldDown;
        if (mTargetHeld > kShieldAfter && mShieldDown == 0U) buttons |= mask(Button::R);
        ThreeDsRecomp::Input::SetButtonHeld(frame, ThreeDsRecomp::Input::Button::Zl, false);
      }
    } else {
      mChangeHeld = 0U;
      mArrow = mArrowHeld = mArrowTapLeft = 0U;
      mWordKey = WordKey::A;
      mMoveAsked = mInPlay = mTargetHeld = mStrike = 0U;
      mMoveButtons = 0U;
      mSprint = false;
    }
  }

  if (mUi.Current() != Play::Screen::None) {
    constexpr float kStick = static_cast<float>(ThreeDsRecomp::Input::kNativeStickMaximum);
    Play::Pad pad;
    pad.Up = (raw & mask(Button::DpadUp)) != 0U;
    pad.Down = (raw & mask(Button::DpadDown)) != 0U;
    pad.Left = (raw & mask(Button::DpadLeft)) != 0U;
    pad.Right = (raw & mask(Button::DpadRight)) != 0U;
    pad.A = (raw & mask(Button::A)) != 0U;
    pad.B = (raw & mask(Button::B)) != 0U;
    pad.X = (raw & mask(Button::X)) != 0U;
    pad.Y = (raw & mask(Button::Y)) != 0U;
    pad.L = (raw & mask(Button::L)) != 0U;
    pad.R = (raw & mask(Button::R)) != 0U;
    pad.ZL = rawZl;
    pad.Change = pad.L || pad.R;
    pad.Start = startPressed;
    pad.StickX = static_cast<float>(frame.Hid.CirclePadX) / kStick;
    pad.StickY = static_cast<float>(frame.Hid.CirclePadY) / kStick;
    startPressed = false;
    const float turn = std::clamp(static_cast<float>(frame.CStick.X) / kStick, -1.0F, 1.0F);
    if (mUi.Current() == Play::Screen::GearBar) {
      // Either stick, L and R choose; the held direction only keeps it open.
      pad.Change = (raw & mArrow) != 0U;
      pad.Up = pad.Down = pad.Left = pad.Right = false;
      if (std::abs(turn) > std::abs(pad.StickX)) pad.StickX = turn, pad.StickY = 0.0F;
    }
    const auto result = mUi.Update(pad, mState);
    if (result.Hold) mElementBow = 0U;
    if (result.Hold && !HoldPlayItem(memory, *result.Hold)) return false;
    if (result.Equip) {
      const std::uint8_t sword = result.Equip->Type == 0U
                                     ? static_cast<std::uint8_t>(result.Equip->Value == 3U && mState.GiantsKnife ? 0x55U : 0x3AU + result.Equip->Value)
                                     : kNoItem;
      if (!ChangeTopScreenEquipment(process, play, player, result.Equip->Type, result.Equip->Value, sword, returnAddress, error))
        return false;
    } else if (const auto sound = CueSound(result.Sound); sound != 0U && !PlayTopScreenUiSound(process, sound, returnAddress, error)) {
      return false;
    }
    outcome->ShowSong = result.ShowSong;
    outcome->Run = result.Run;
    if (result.Run == Play::Command::Map || result.Run == Play::Command::Save) mPageFollows = 60U;
    if (result.Run != Play::Command::None) mUi.Close();

    // The equipment tab looks at Link from the front; the right stick turns
    // around Link.
    const bool look = mUi.Current() == Play::Screen::Pause && mUi.CurrentTab() == Play::Tab::Equipment;
    std::array<float, 3> position{};
    std::uint16_t facing = 0U;
    if (look && ReadVector(memory, player + 0x28U, &position) && memory.Read16(player + 0x36U, &facing)) {
      if (std::abs(turn) > 0.15F) mTurn = std::remainder(mTurn + turn * 3.0F, 360.0F);
      const float height = mState.Child ? 44.0F : 66.0F, distance = height * 2.0F;
      const float yaw = static_cast<float>(static_cast<std::int16_t>(facing)) * 180.0F / 32768.0F + mTurn;
      const float radians = yaw * 3.14159265F / 180.0F;
      camera.SetPose({position[0] + std::sin(radians) * distance, position[1] + height * 0.42F, position[2] + std::cos(radians) * distance},
                     yaw + 180.0F, 0.0F);
      mOwnsCamera = true;
    } else if (mOwnsCamera) {
      camera.SetActive(false);
      mOwnsCamera = false;
    }
    if (mUi.Current() == Play::Screen::None) mArrow = mArrowHeld = 0U;
    if (mUi.Current() == Play::Screen::None) mReleaseButtons = raw, mReleaseZl = rawZl, mReleaseZr = rawZr;
    if (result.Hold || result.Equip) (void)ReadPlaySnapshot(memory, &mState);
    buttons = 0U;
    frame.Hid.CirclePadX = frame.Hid.CirclePadY = 0;
    frame.Hid.TouchPressed = false;
    frame.CStick = {};
    ThreeDsRecomp::Input::SetButtonHeld(frame, ThreeDsRecomp::Input::Button::Zl, false);
    ThreeDsRecomp::Input::SetButtonHeld(frame, ThreeDsRecomp::Input::Button::Zr, false);
  }
  HoldWorld(memory, mUi.Current() != Play::Screen::None);
  return true;
}

bool ShowsActionWord(std::span<const oot3d::ui::UiPrimitive> hud) {
  return std::any_of(hud.begin(), hud.end(), [](const oot3d::ui::UiPrimitive &primitive) {
    return primitive.owner_address == kActionOwner && primitive.layer == 13U && primitive.visible;
  });
}

// The rupee at the bottom left.
const oot3d::ui::UiPrimitive *FindRupee(const std::vector<oot3d::ui::UiPrimitive> &hud) {
  const oot3d::ui::UiPrimitive *rupee = nullptr;
  for (const auto &primitive : hud) {
    const auto &at = primitive.destination;
    if (primitive.role == oot3d::ui::UiPrimitiveRole::TouchControl && primitive.visible && at.x < 40.0F && at.y > 205.0F &&
        (rupee == nullptr || at.y > rupee->destination.y))
      rupee = &primitive;
  }
  return rupee;
}

// The number beside it in the menus' letters.
void WriteRupees(std::vector<oot3d::ui::UiPrimitive> &hud, const Play::Snapshot &state) {
  const auto *rupee = FindRupee(hud);
  if (rupee == nullptr) return;
  const auto place = rupee->destination;
  const float middle = place.y + place.height * 0.5F;
  float alpha = 0.0F;
  const auto digits = std::erase_if(hud, [&](const oot3d::ui::UiPrimitive &primitive) {
    const auto &at = primitive.destination;
    const float x = at.x + at.width * 0.5F, y = at.y + at.height * 0.5F;
    if (&primitive == rupee || x < place.x + place.width || x > place.x + place.width + 40.0F ||
        std::abs(y - middle) > place.height * 0.4F || at.height > place.height * 1.2F)
      return false;
    if (primitive.visible) alpha = std::max(alpha, primitive.color.alpha);
    return true;
  });
  if (digits == 0U || alpha <= 0.0F) return;
  constexpr float kSize = 10.4F;
  const Menu::Palette palette;
  auto color = state.Rupees >= Play::WalletRoom(state) ? Menu::MenuColor(0x7CF25A) : palette.Text;
  color.alpha *= alpha;
  Menu::AppendText(hud, Menu::Draw::Lettering(kSize, color, palette, Menu::TextAlign::Left, 14U), place.x + place.width + 2.2F,
                   Menu::Draw::CenteredBaseline(kSize, place.y, place.height), std::to_string(state.Rupees));
}

void ApplyModernHud(std::vector<oot3d::ui::UiPrimitive> &hud, const TopScreenUiConfig &config, const Play::Snapshot &state,
                    bool actionShown, const Play::Look &look) {
  using oot3d::ui::UiPrimitiveRole;
  WriteRupees(hud, state);
  struct Ring {
    bool Known = false;
    float X = 0.0F, Y = 0.0F;
  };
  // The cluster's rings in the order of its quads: X, Y, ZR, ZL, B; then A.
  std::array<Ring, 6> rings{};
  float alpha = 0.0F;
  for (const auto &primitive : hud) {
    if (primitive.owner_address != 0x005C9940U || primitive.role != UiPrimitiveRole::TouchControl || primitive.layer != 12U ||
        primitive.source_quad > 4U || !(primitive.destination.width > 0.0F))
      continue;
    const auto &at = primitive.destination;
    rings[primitive.source_quad] = {true, at.x + at.width * 0.5F, at.y + at.height * 0.5F};
    if (primitive.visible) alpha = std::max(alpha, primitive.color.alpha);
  }
  if (!rings[2].Known) return;
  const auto group = ResolveTopScreenActionGroup(config);
  rings[5] = {true, group.X, group.Y};
  const bool swordOnB = state.ButtonB == kNoItem || (state.ButtonB >= 0x3BU && state.ButtonB <= 0x3DU) || state.ButtonB == 0x55U;
  const float scale = config.HudScale > 0.0F ? config.HudScale : 1.0F;
  const float left = 400.0F - 185.0F * scale - static_cast<float>(config.HudMarginX);
  const float bottom = 90.0F * scale + static_cast<float>(config.HudMarginY);
  std::erase_if(hud, [&](const oot3d::ui::UiPrimitive &primitive) {
    if (primitive.owner_address == kActionOwner && primitive.layer == 12U) return true; // its ring
    const auto &at = primitive.destination;
    const float x = at.x + at.width * 0.5F, y = at.y + at.height * 0.5F;
    if (!(x > left && x <= 430.0F && y < bottom) || primitive.role == UiPrimitiveRole::Minimap || at.width > 200.0F) return false;
    std::size_t nearest = 5U;
    for (std::size_t index = 0; index < rings.size(); ++index)
      if (rings[index].Known && std::hypot(x - rings[index].X, y - rings[index].Y) < std::hypot(x - rings[nearest].X, y - rings[nearest].Y))
        nearest = index;
    return nearest == 5U ? !actionShown : nearest == 4U ? swordOnB : true;
  });
  if (alpha <= 0.0F) return;

  constexpr float kSize = 24.0F, kRight = 397.0F, kTop = 19.0F, kPrompt = 9.0F;
  constexpr float kX = kRight - kSize, kMiddle = kRight - kSize * 0.5F;
  Menu::Palette palette;
  Menu::Draw::SquareSlot(hud, {kX, kTop, kSize, kSize}, Menu::kDp, false, 12U, 0.92F * alpha);
  const auto text = [&](float x, float baseline, float size, const std::string &label, Menu::TextAlign align, oot3d::ui::UiColor color) {
    color.alpha *= alpha;
    Menu::AppendText(hud, Menu::Draw::Lettering(size, color, palette, align, 14U), x, baseline, label);
  };
  const auto prompt = [&](Play::Control control) -> const std::string & { return look.Prompts[static_cast<std::size_t>(control)]; };
  // The change button between the marks of the items on either side.
  const auto &change = prompt(Play::Control::ChangeItem);
  text(kMiddle, kTop - 3.4F, kPrompt, change, Menu::TextAlign::Center, palette.Text);
  const float beside = Menu::MeasureText(Menu::FontStyle::Heading, kPrompt, change) * 0.5F + 1.6F;
  for (const float side : {-1.0F, 1.0F})
    for (int mark = 0; mark < 2; ++mark) {
      const float at = kMiddle + side * (beside + 0.9F + 3.2F * static_cast<float>(mark));
      Menu::Draw::Quad(hud, {at - 0.9F, kTop - 7.4F, 1.8F, 1.8F}, {1.0F, 1.0F, 1.0F, alpha * (mark == 0 ? 0.75F : 0.45F)}, 13U);
    }
  text(kMiddle, kTop + kSize + 9.4F, kPrompt, prompt(Play::Control::UseItem), Menu::TextAlign::Center, palette.Text);
  const auto *region = state.HeldItem == kNoItem ? nullptr : oot3d::ui::Oot3dItemIconAtlasRegion(static_cast<oot3d::ui::ItemId>(state.HeldItem));
  if (region == nullptr) return;
  oot3d::ui::UiPrimitive icon;
  icon.subsystem = oot3d::ui::UiSubsystem::GameplayHud;
  icon.role = UiPrimitiveRole::AssignedItem;
  icon.texture = look.ItemIcons;
  icon.destination = {kX, kTop, kSize, kSize};
  icon.uv = {static_cast<float>(region->rect.x) / 512.0F, static_cast<float>(region->rect.y) / 512.0F,
             static_cast<float>(region->rect.width) / 512.0F, static_cast<float>(region->rect.height) / 512.0F};
  icon.color.alpha = alpha;
  icon.layer = 13U;
  hud.push_back(icon);
  // The bow with an element shoots the bow's arrows.
  const bool element = state.HeldItem >= 0x38U && state.HeldItem <= 0x3AU;
  for (const auto &cell : Play::HoldableItems(state))
    if ((element ? cell.Slot == 3U : cell.Equipped) && cell.Count >= 0)
      text(kRight - 1.8F, kTop + kSize - 2.0F, 8.4F, std::to_string(cell.Count), Menu::TextAlign::Right,
           cell.Full ? Menu::MenuColor(0x7CF25A) : palette.Text);
}

void KeepPauseHud(std::vector<oot3d::ui::UiPrimitive> &hud, const Play::Snapshot &state) {
  // The rupee at the bottom left goes up into the band, beside its number.
  constexpr float kUnit = 240.0F / 1080.0F, kTall = 54.0F * kUnit;
  std::optional<oot3d::ui::UiPrimitive> rupee;
  if (const auto *found = FindRupee(hud)) rupee = *found;
  using Role = oot3d::ui::UiPrimitiveRole;
  std::erase_if(hud, [](const oot3d::ui::UiPrimitive &primitive) {
    const auto &at = primitive.destination;
    if (primitive.role == Role::TouchControl || primitive.role == Role::ActionButton || primitive.role == Role::AssignedItem ||
        primitive.role == Role::Minimap)
      return true;
    // Hearts and magic at the top left; the menu's band has the rupees.
    return at.x + at.width * 0.5F > 150.0F || at.y > 32.0F;
  });
  if (!rupee || !(rupee->destination.height > 0.0F)) return;
  const auto place = Play::PauseRupeePlace(state);
  const float wide = rupee->destination.width * kTall / rupee->destination.height;
  rupee->destination = {200.0F + place[0] * kUnit - wide, place[1] * kUnit - kTall * 0.5F, wide, kTall};
  hud.push_back(*rupee);
}

} // namespace Oot3dNativeGame
