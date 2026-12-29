#include "mm3d_play_runtime.h"

#include "mm3d_scene_script.h"
#include "mm3d_flip.h"
#include "mm3d_sheets.h"

#include "../dekui/form_camera.h"

#include "oot3d_menu_draw.h"
#include "oot3d_native_a32_input.h"
#include "oot3d_native_a32_process.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <exception>
#include <span>

namespace Oot3dNativeGame::Mm3dPlay {
namespace {

using Button = NativeA32HidButton;
using Play::Cue;
using Play::kNoItem;

// The save (Common) and what lies in it.
constexpr std::uint32_t kSave = 0x7751D8U;
constexpr std::uint32_t kButtonItems = kSave + 0x152U; // B, Y, X, I, II; then the B of the other forms
constexpr std::uint32_t kButtonSlots = kSave + 0x166U;
constexpr std::uint32_t kInventory = kSave + 0x17CU;   // 24 items, 24 masks, 7 bottles
constexpr std::uint32_t kAmmo = kSave + 0x1B8U;        // by the items' places
// Which of the console's buttons carry the one item and the one mask.
constexpr std::uint32_t kMaskButton = 1U, kItemButton = 2U;

constexpr std::uint32_t kViewPointer = 0x656B5CU, kViewInPlay = 0x1F8U;
constexpr std::uint32_t kScreens = 0x656B00U, kActiveScreen = 0x72F5C4U, kNextScreen = 0x72F5C8U;
enum PlayField : std::uint32_t {
  kState = 0x13CU, kScene = 0x148U, kPauseFlags = 0xAACU, kLetterbox = 0xCCACU, kPlayer = 0x20DCU, kActionWord = 0x864CU,
  kButtonAlpha = 0x8676U, kNoBottles = 0x869BU, kNoMasks = 0x86A1U, kNoItems = 0x86A3U, kTransition = 0xC529U, kEntering = 0xC85AU,
};
enum Word : std::uint16_t { kAttack = 0x00, kHop = 0x05, kNone = 0x0A, kPutAway = 0x13, kRoll = 0x33 };

constexpr std::uint32_t kPlayEffect = 0x2004D4U;  // (sound)
constexpr std::uint32_t kPlayerRoll = 0x220014U;  // (play, player, whole; s0 from which frame)
constexpr std::uint32_t kPlayerJump = 0x1F3BC4U;  // (play, player, voice)
constexpr std::uint32_t kInAir = 0x1E1260U;       // what he does in a jump
constexpr std::uint32_t kStartJump = 0x1EE910U;   // (play, player, animation, voice; s0 how fast upwards)
// The two flips he does in some of his own jumps: animation, two landings, a last one.
constexpr std::uint32_t kFlips = 0x68EA88U, kFirstFlip = 4U, kFlipVoice = 0x010007F9U;
constexpr std::uint32_t kMaskSteps = 10U;         // a mask waits on its button, then the button is pressed
constexpr std::uint32_t kHeldByUs = 0x4000U;      // beside the game's own pause bits
// Actors stand still while this halfword is not zero (0x15F7E0 in the play's
// update); the pause bits alone only stop the clock.
constexpr std::uint32_t kWorldOwner = 0x66889CU, kWorldHeld = 0x764U;
constexpr std::uint16_t kOurHold = 0x4D5AU;
constexpr std::uint32_t kGround = 0x88U; // in an actor
constexpr std::uint32_t kCamera = 0x408U;  // the first of the four in the play state

struct Reader {
  NativeA32Memory &Memory;
  bool Good = true;
  std::uint8_t Byte(std::uint32_t at) {
    std::uint8_t value = 0U;
    Good = Memory.Read8(at, &value) && Good;
    return value;
  }
  std::uint16_t Half(std::uint32_t at) {
    std::uint16_t value = 0U;
    Good = Memory.Read16(at, &value) && Good;
    return value;
  }
  std::uint32_t Word(std::uint32_t at) {
    std::uint32_t value = 0U;
    Good = Memory.Read32(at, &value) && Good;
    return value;
  }
};

std::uint32_t CueSound(Cue cue) {
  switch (cue) {
  case Cue::Move: return 0x01000775U;
  case Cue::Accept: return 0x01000774U;
  case Cue::Refuse: return 0x01000772U;
  case Cue::Close: return 0x01000776U;
  default: return 0U;
  }
}

// The background music sinks while the pause menu is open. The sound manager
// has five music players, and places and scenes use different ones. Each keeps
// a handle, the volume now, its step and the steps left.
bool FadeMusic(NativeA32Process &process, bool low, bool atOnce, MusicVolumes *before, std::uint32_t returnAddress, std::string *error) {
  constexpr std::uint32_t kManager = 0x7CB49CU, kPlayers = 0x4FCU, kPlayerSize = 0x30U, kVolume = 0x10U, kFade = 0x1F5850U, kFadeSteps = 12U;
  constexpr float kLow = 0.36F, kSilent = -1.0F;
  auto &memory = process.Memory();
  for (std::uint32_t player = 0U; player < before->size(); ++player) {
    float &kept = (*before)[player];
    const std::uint32_t at = kManager + kPlayers + player * kPlayerSize;
    Reader read{memory};
    const bool plays = read.Word(at) != 0U;
    const float now = std::bit_cast<float>(read.Word(at + kVolume));
    if (low) kept = plays && read.Good ? now : kSilent;
    if (!plays || !read.Good || kept < 0.0F) continue;
    if (!low && now > kept) continue; // another song by now
    auto state = process.PrimaryThreadState();
    state.r[0] = kManager, state.r[1] = player, state.r[2] = atOnce ? 1U : kFadeSteps;
    state.vfp[0] = std::bit_cast<std::uint32_t>(low ? kept * kLow : kept);
    if (!process.InvokeFunctionWithState(kFade, state, returnAddress, error)) return false;
  }
  return true;
}

bool PlaySound(NativeA32Process &process, std::uint32_t sound, std::uint32_t returnAddress, std::string *error) {
  const std::array<std::uint32_t, 1> arguments{sound};
  return sound == 0U || process.InvokeFunction(kPlayEffect, arguments, returnAddress, error);
}

// Puts something on one of the console's buttons, for every form at once.
bool PutOnButton(NativeA32Memory &memory, std::uint32_t button, const Play::HoldItem &hold) {
  return memory.Write8(kButtonItems + button, hold.Item) && memory.Write8(kButtonSlots + button, hold.Slot);
}

// The game's own page: 2 the notebook, 4 the items, 5 the map.
bool OpenGameScreen(NativeA32Process &process, std::uint32_t play, std::uint32_t screen, std::uint32_t returnAddress, std::string *error) {
  auto &memory = process.Memory();
  Reader read{memory};
  const auto page = read.Word(kScreens + 4U * screen);
  if (!read.Good || page == 0U) return true;
  memory.Write32(kNextScreen, page);
  memory.Write16(play + kPauseFlags, 1U);
  memory.Write8(play + kLetterbox, 0U);
  // As the game does it: the interface is told, if it is not told already.
  const auto asks = read.Word(play + 0xCAA8U), tells = read.Word(play + 0xCAA0U);
  if (read.Byte(play + 0xCAADU) == 0U) memory.Write32(play + 0xCAB0U, 0U);
  if (asks == 0U) return true;
  std::uint32_t knows = 0U;
  const std::array<std::uint32_t, 2> arguments{play + 0xC860U, 0U};
  if (!process.InvokeFunctionWithResult(asks, std::span(arguments).first(1U), returnAddress, &knows, error)) return false;
  return knows != 0U || tells == 0U || process.InvokeFunction(tells, arguments, returnAddress, error);
}

} // namespace

// Link and what may be asked of him now.
struct PlayRuntime::Link {
  std::uint32_t Play = 0U, Player = 0U, Action = 0U;
  std::uint16_t Word = kNone;
  Form Shape = Form::Human;
  bool Free = false;     // standing, walking or running
  bool OnFoot = false;   // could be free in a moment
  bool Guarding = false; // a target held or the shield up
  bool Aiming = false;   // looking through his eyes
  bool Swimming = false;
  bool Jumping = false;  // in the air with his hands free, himself
  bool Holding = false;  // the shield of his form, which roots him
};

bool ReadState(NativeA32Memory &memory, State *state) {
  *state = {};
  if (!memory.IsMapped(kSave, 0x1400U)) return false;
  Reader read{memory};
  state->Game = &Catalogue();
  const auto form = read.Byte(kSave + 0x26U);
  state->Link = form <= 4U ? static_cast<Form>(form) : Form::Human;
  for (std::uint32_t slot = 0; slot < state->Items.size(); ++slot) {
    state->Items[slot] = read.Byte(kInventory + slot);
    state->Masks[slot] = read.Byte(kInventory + kFirstMaskSlot + slot);
  }
  for (std::uint32_t slot = 0; slot < state->Ammo.size(); ++slot) state->Ammo[slot] = read.Byte(kAmmo + slot);
  for (std::uint32_t slot = 0; slot < state->Bottles.size(); ++slot) state->Bottles[slot] = read.Byte(kInventory + kFirstBottleSlot + slot);
  const auto gear = read.Half(kSave + 0x17AU);
  state->Sword = static_cast<std::uint8_t>(gear & 0xFU);
  state->Shield = static_cast<std::uint8_t>(gear >> 4U & 0xFU);
  state->Upgrades = read.Word(kSave + 0x1F4U);
  state->Quest = read.Word(kSave + 0x1F8U);
  state->Rupees = static_cast<std::int16_t>(read.Half(kSave + 0x140U));
  state->HealthRoom = static_cast<std::int16_t>(read.Half(kSave + 0x13AU));
  state->Health = static_cast<std::int16_t>(read.Half(kSave + 0x13CU));
  state->MagicRoom = static_cast<std::int16_t>(48 * std::min<int>(read.Byte(kSave + 0x13EU), 2));
  state->Magic = static_cast<std::int16_t>(std::min<int>(read.Byte(kSave + 0x13FU), state->MagicRoom));
  state->HeldItem = read.Byte(kButtonItems + kItemButton);
  state->HeldSlot = read.Byte(kButtonSlots + kItemButton);
  state->WornMask = state->Link != Form::Human ? MaskOfForm(state->Link) : MaskOfNumber(read.Byte(kSave + 0x08U));
  for (std::uint32_t kind = 0; kind < kFairyKinds - 1U; ++kind) state->StrayFairies[kind + 1U] = read.Byte(kSave + 0x210U + kind);
  state->SwampSkulltulas = read.Half(kSave + 0x1210U);
  state->OceanSkulltulas = read.Half(kSave + 0x1212U);
  // In the order of the song sheet; the two turned round come with the first.
  constexpr std::array<std::uint8_t, Play::kSongCount> kSongBits{12, 13, 16, 8, 12, 14, 6, 9, 12, 15, 7, 10};
  constexpr std::array<const char *, Play::kSongCount> kNotes{"201201", "321321", "014014", "3432132", "102102", "432432",
                                                              "4343020", "2321243", "220011", "134134", "02302320", "210124"};
  for (std::size_t song = 0; song < Play::kSongCount; ++song) {
    state->Songs[song].Learned = (state->Quest >> kSongBits[song] & 1U) != 0U;
    for (const char *note = kNotes[song]; *note != '\0'; ++note)
      state->Songs[song].Notes.push_back(static_cast<std::uint8_t>(*note - '0'));
  }
  return read.Good;
}

PlayRuntime::~PlayRuntime() {
  if (mPainter.joinable()) mPainter.join();
}

void PlayRuntime::Load(FileReader read, std::uint8_t systemLanguage) {
  mRead = std::move(read);
  mTexts.Load(mRead("eu", MessageFile(systemLanguage)));
  mPainter = std::thread([this] {
    IconSheet sheet;
    try {
      sheet = DrawIconSheet(mRead);
    } catch (const std::exception &) {
      return; // another edition's files: the slots stay empty
    }
    const std::scoped_lock lock(mSheetMutex);
    mSheet = std::move(sheet);
    ++mSheetVersion;
  });
}

void PlayRuntime::Prepare(FileReader read, std::uint8_t systemLanguage, std::function<std::vector<std::uint8_t>()> plates) {
  UseSharpSheets(std::move(read), systemLanguage, std::move(plates));
}

bool PlayRuntime::Resolve(oot3d::ui::UiTexturePixels &pixels) {
  const std::scoped_lock lock(mSheetMutex);
  if (mSheet.Rgba8.empty()) {
    // Nothing yet: a clear point, looked at again.
    pixels.width = pixels.height = 1U;
    pixels.rgba8.assign(4U, 0U);
    pixels.provisional = true;
    return true;
  }
  pixels.width = static_cast<std::uint16_t>(mSheet.Width);
  pixels.height = static_cast<std::uint16_t>(mSheet.Height);
  pixels.rgba8 = mSheet.Rgba8;
  return true;
}

Play::ItemModelView::Loaded PlayRuntime::Models(std::uint8_t item) const {
  auto found = ReadItemModels(item, mRead);
  return {std::move(found.Models), found.Turn};
}

void PlayRuntime::CompleteLook(Play::Look &look) const {
  look.ItemIcons.semantic_name = std::string(kIconSheet);
  look.IconPlace = [](std::uint8_t item) { return IconPlace(item); };
  // The cross stays Restoration's.
  const auto cross = [&](Play::Control control, const char *does) {
    auto &prompt = look.Prompts[static_cast<std::size_t>(control)];
    if (const auto end = prompt.find('\t'); end != std::string::npos) prompt.resize(end);
    if (!prompt.empty()) prompt += std::string("\t") + does;
  };
  cross(Play::Control::DpadUp, "Goron Mask");
  cross(Play::Control::DpadDown, "Deku Mask");
  cross(Play::Control::DpadLeft, "Zora Mask");
  cross(Play::Control::DpadRight, "Ocarina");
  // The console's buttons in the game's words, as they are now.
  const auto button = [prompts = look.Prompts](std::uint8_t item, unsigned key) {
    using Play::Control;
    const bool mask = item >= 0x32U && item <= 0x49U, ocarina = item == 0U;
    Control control = mask ? Control::TabPrevious : Control::UseItem;
    if (key == 1U) control = item == 0x08U ? Control::PutAway : Control::NoteA;
    if (key == 2U) control = Control::Attack;
    if (key == 0x11U) control = Control::Move;
    if (ocarina && key >= 3U && key <= 6U) control = std::array{Control::NoteX, Control::NoteY, Control::NoteL, Control::NoteR}[key - 3U];
    return prompts[static_cast<std::size_t>(control)];
  };
  look.Text = [this, button](std::uint8_t item) {
    return mTexts.Item(item, [&](unsigned key) { return button(item, key); });
  };
  look.SongName = [this](std::uint8_t song) { return mTexts.Song(song); };
}

NativeControlAction PlayRuntime::WordButton() const {
  if (mInPlay != 0U && mWord == kNone) return NativeControlAction::Count;
  if (mInPlay == 0U || mWord == kHop || mWord == kAttack) return NativeControlAction::A;
  return mWord == kPutAway ? NativeControlAction::Y : NativeControlAction::B;
}

Play::Cinematic PlayRuntime::Cinematic(NativeA32Memory &memory) const {
  // The scene's frame, whether one runs; the window of the game's texts with
  // what it does (0 closed, 9 asks), the text's number and, for a tune, more.
  constexpr std::uint32_t kSceneFrame = 0x2448U, kSceneRuns = 0x244CU;
  constexpr std::uint32_t kTextWindow = 0x6B372CU, kTextDoes = 0x3DCU, kTextNumber = 0x3F4U, kTextTune = 0x42CU, kTextAsks = 9U;
  Play::Cinematic scene;
  Reader read{memory};
  scene.Title = read.Word(kSave + 0x1361CU) != 0U || !read.Good;
  const auto view = read.Word(kViewPointer);
  if (scene.Title || view <= kViewInPlay || !memory.IsMapped(view - kViewInPlay, 0xD000U)) return scene;
  const auto play = view - kViewInPlay, window = read.Word(kTextWindow);
  if (read.Half(play + kState) != 0x0402U) return scene;
  // Most scenes of this game have no script: whoever starts them (a mask he
  // puts on, a chest, a door, someone he meets) only holds Link. Plain talk and
  // his ocarina hold him as well and are the player's own.
  constexpr std::uint32_t kDirected = 0x30000000U, kTalking = 0x40U, kPlaysOcarina = 0x1E1CB8U;
  const auto player = read.Word(play + kPlayer);
  bool directed = false;
  if (player != 0U && memory.IsMapped(player, 0x12800U)) {
    const auto flags = read.Word(player + 0x11DB0U);
    directed = (flags & kDirected) != 0U && (flags & kTalking) == 0U && read.Word(player + 0xE14U) != kPlaysOcarina;
  }
  const bool scripted = read.Word(play + kSceneRuns) != 0U;
  // A scene can leave him to the player before its script is over.
  scene.InPlay = mHisToMove;
  scene.Running = !scene.InPlay && (scripted || directed);
  // A change of form he has seen before is cut short by a press.
  scene.Yields = directed && !scripted;
  std::uint32_t does = 0U, number = 0U, tune = 0U;
  if (window != 0U && memory.IsMapped(window, 0xA34U))
    does = read.Word(window + kTextDoes), number = read.Word(window + kTextNumber), tune = read.Word(window + kTextTune);
  scene.Talks = does != 0U;
  scene.Asks = does == kTextAsks || (scene.Talks && tune != 0U) || read.Word(kActiveScreen) == read.Word(kScreens + 4U * 7U);
  scene.Moment = (number << 16U) ^ (does << 12U) ^ read.Half(play + kSceneFrame);
  return scene;
}

void PlayRuntime::LeaveOutFrames(NativeA32Memory &memory) {
  // The scene's frame and state (1 while its script runs), and the script.
  constexpr std::uint32_t kSceneFrame = 0x2448U, kSceneRuns = 0x244CU, kSceneScript = 0x2688U;
  Reader read{memory};
  const auto view = read.Word(kViewPointer);
  if (!read.Good || view <= kViewInPlay || !memory.IsMapped(view - kViewInPlay, 0xD000U)) return;
  const auto play = view - kViewInPlay, script = read.Word(play + kSceneScript), frame = read.Word(play + kSceneFrame);
  if (read.Word(play + kSceneRuns) != 1U || script == 0U || frame > 0xFFFFU) return;
  if (script != mScript || frame < mScriptFrame || mScriptFrame == 0U) {
    const auto stops = ReadSceneStops(script, [&](std::uint32_t at) -> std::optional<std::uint32_t> {
      std::uint32_t value = 0U;
      if (!memory.IsMapped(at, 4U) || !memory.Read32(at, &value)) return std::nullopt;
      return value;
    });
    mStops = stops.value_or(std::vector<std::uint16_t>{});
    mScript = script;
  }
  mScriptFrame = frame;
  if (const auto on = SceneGoesOnFrom(mStops, static_cast<std::uint16_t>(frame)); on != frame && memory.Write16(play + kSceneFrame, on))
    mScriptFrame = on;
}

bool PlayRuntime::Update(NativeA32Process &process, NativeA32InputFrame &frame, std::uint32_t returnAddress, Outcome *outcome,
                         std::string *error) {
  namespace Input = ThreeDsRecomp::Input;
  *outcome = {};
  auto &memory = process.Memory();
  const auto mask = [](Button button) { return NativeA32HidButtonMask(button); };
  auto &buttons = frame.Hid.Buttons;
  const std::uint32_t raw = buttons;
  const bool rawZl = Input::IsButtonHeld(frame, Input::Button::Zl), rawZr = Input::IsButtonHeld(frame, Input::Button::Zr);
  const std::uint32_t pressed = raw & ~mPrevious;
  mPrevious = raw;

  Reader read{memory};
  Link link;
  bool gameplay = ReadState(memory, &mState);
  mState.HasState = HasState;
  const auto view = read.Word(kViewPointer);
  link.Play = view - kViewInPlay;
  gameplay = gameplay && view > kViewInPlay && memory.IsMapped(link.Play, 0xD000U);
  std::uint16_t paused = 0U;
  bool inPlace = false; // the play itself is on, no screen of the game's
  if (gameplay) {
    paused = read.Half(link.Play + kPauseFlags);
    inPlace = read.Half(link.Play + kState) == 0x0402U && read.Word(kSave + 0x1361CU) == 0U && (paused & ~kHeldByUs) == 0U &&
              read.Word(kActiveScreen) == read.Word(kScreens + 4U) && read.Word(kNextScreen) == 0U;
    link.Player = read.Word(link.Play + kPlayer);
    const auto cutscene = static_cast<std::int32_t>(read.Word(kSave + 0x1CU));
    gameplay = read.Good && read.Half(link.Play + kState) == 0x0402U && link.Player != 0U && memory.IsMapped(link.Player, 0x12800U) &&
               read.Word(kSave + 0x1361CU) == 0U && cutscene >= 0 && cutscene < 0xFFF0 && read.Byte(link.Play + kTransition) == 0U &&
               read.Byte(link.Play + kEntering) == 0U && read.Half(kSave + 0x13CU) != 0U &&
               read.Word(kActiveScreen) == read.Word(kScreens + 4U) && read.Word(kNextScreen) == 0U && (paused & ~kHeldByUs) == 0U;
    mState.NoItems = read.Byte(link.Play + kNoItems) != 0U;
    mState.NoMasks = read.Byte(link.Play + kNoMasks) != 0U;
    mState.NoBottles = read.Byte(link.Play + kNoBottles) != 0U;
    mState.Scene = read.Half(link.Play + kScene);
  }
  if (gameplay) {
    const auto flags = read.Word(link.Player + 0x11DB0U);
    link.Action = read.Word(link.Player + 0xE14U);
    link.Word = read.Half(link.Play + kActionWord);
    mWord = link.Word;
    link.Shape = mState.Link;
    // Held by the story, talking, dying or changing form.
    constexpr std::uint32_t kNotHis = 0x300000E1U;
    gameplay = read.Good && (flags & kNotHis) == 0U;
    // In his arms, on a ledge, a ladder, in the air, a horse, the water.
    constexpr std::uint32_t kBusy = 0x08A46C02U;
    constexpr std::array<std::uint32_t, 4> kFreeActions{0x1FC924U, 0x1DD828U, 0x203500U, 0x231E00U};
    link.Aiming = (flags & 0x100000U) != 0U;
    link.Swimming = (flags & 0x8000000U) != 0U;
    link.Guarding = (flags & 0x438000U) != 0U;
    link.OnFoot = (flags & kBusy) == 0U && !link.Aiming && (read.Half(link.Player + 0x94U) & 1U) != 0U;
    link.Free = link.OnFoot && std::find(kFreeActions.begin(), kFreeActions.end(), link.Action) != kFreeActions.end();
    link.Jumping = link.Action == kInAir && link.Shape == Form::Human && (flags & kBusy & ~0x40000U) == 0U;
    link.Holding = link.Shape == Form::Goron || link.Shape == Form::Deku;
    mHudAlpha = static_cast<float>(std::min<std::uint16_t>(read.Half(link.Play + kButtonAlpha + 2U * kItemButton), 255U)) / 255.0F;
  } else if (mUi.Current() != Play::Screen::None) {
    mUi.Close();
  }
  mHisToMove = gameplay;
  mReleaseButtons &= raw;
  mReleaseZl = mReleaseZl && rawZl;
  mReleaseZr = mReleaseZr && rawZr;
  // START and SELECT are never the game's own while the place is played: it
  // would open its old screens, even on the way out of a place, and then go on
  // using what it frees there.
  if (!gameplay && inPlace) buttons &= ~(mask(Button::Start) | mask(Button::Select));
  // Its map stands alone: the shoulders would lead on to the old pages.
  if (!gameplay && read.Word(kActiveScreen) != 0U && read.Word(kActiveScreen) == read.Word(kScreens + 4U * 5U)) {
    buttons &= ~(mask(Button::L) | mask(Button::R));
    Input::SetButtonHeld(frame, Input::Button::Zl, false);
    Input::SetButtonHeld(frame, Input::Button::Zr, false);
  }
  if (!gameplay) {
    mHudAlpha = 0.0F;
    mItemsHeld = mMasksHeld = mInPlay = mMoveAsked = mTargetHeld = mStrike = mMaskPress = 0U;
    mMoveButtons = 0U;
    mSprint = mDoes = false;
  }

  if (gameplay && mUi.Current() == Play::Screen::None) {
    ++mInPlay;
    buttons &= ~mReleaseButtons;
    if (mReleaseZl) Input::SetButtonHeld(frame, Input::Button::Zl, false);
    if (mReleaseZr) Input::SetButtonHeld(frame, Input::Button::Zr, false);
    // Nothing on the button yet: what another one has moves to it.
    if (mState.HeldItem == kNoItem)
      for (const std::uint32_t other : {kMaskButton, 3U, 4U}) {
        const Play::HoldItem hold{read.Byte(kButtonItems + other), read.Byte(kButtonSlots + other)};
        if (hold.Item == kNoItem || (hold.Slot >= kFirstMaskSlot && hold.Slot < kFirstBottleSlot)) continue;
        if (PutOnButton(memory, kItemButton, hold)) mState.HeldItem = hold.Item, mState.HeldSlot = hold.Slot;
        break;
      }
    mUi.NoteHeldItem(mState.HeldItem, mState);
    mUi.NoteWornMask(mState.WornMask);

    // R the items, L the masks: a short press takes the last one, a long one
    // opens the row.
    constexpr std::uint32_t kTap = 10U;
    const auto change = [&](Button button, std::uint32_t &held) {
      const bool down = (buttons & mask(button)) != 0U;
      const bool tapped = !down && held != 0U && held < kTap;
      held = down ? held + 1U : 0U;
      return tapped;
    };
    const bool itemTap = change(Button::R, mItemsHeld), maskTap = change(Button::L, mMasksHeld);
    const auto opens = [&](Play::Bar bar) {
      if (mState.Game->Holdable(mState, bar).empty()) return PlaySound(process, CueSound(Cue::Refuse), returnAddress, error);
      mUi.OpenItemBar(mState, bar);
      return PlaySound(process, CueSound(Cue::Accept), returnAddress, error);
    };
    if ((pressed & buttons & mask(Button::Start)) != 0U) {
      mUi.OpenPause();
      if (!PlaySound(process, CueSound(Cue::Accept), returnAddress, error)) return false;
    } else if (mItemsHeld == kTap) {
      if (!opens(Play::Bar::Items)) return false;
    } else if (mMasksHeld == kTap) {
      if (!opens(Play::Bar::Masks)) return false;
    } else if (itemTap) {
      if (const auto previous = mUi.PreviousItem(mState))
        if (!PutOnButton(memory, kItemButton, *previous) || !PlaySound(process, CueSound(Cue::Accept), returnAddress, error)) return false;
    } else if (maskTap) {
      if (const auto previous = mUi.PreviousItem(mState, Play::Bar::Masks); previous && PutOnButton(memory, kMaskButton, *previous))
        mMaskPress = kMaskSteps;
    }
    if ((pressed & buttons & mask(Button::Select)) != 0U && !OpenGameScreen(process, link.Play, 5U, returnAddress, error)) return false;
    buttons &= ~mask(Button::Select);
    if (mUi.Current() == Play::Screen::None) {
      if (!Move(process, frame, link, raw, mInPlay > 6U ? pressed & buttons : 0U, returnAddress, error)) return false;
      // The game itself puts the mask on or off: it checks whether it may.
      if (mMaskPress != 0U && --mMaskPress < kMaskSteps - 4U && mMaskPress != 0U) buttons |= mask(Button::Y);
    }
  }

  if (mUi.Current() != Play::Screen::None) {
    constexpr float kStick = static_cast<float>(Input::kNativeStickMaximum);
    Play::Pad pad;
    pad.Up = (raw & mask(Button::DpadUp)) != 0U, pad.Down = (raw & mask(Button::DpadDown)) != 0U;
    pad.Left = (raw & mask(Button::DpadLeft)) != 0U, pad.Right = (raw & mask(Button::DpadRight)) != 0U;
    pad.A = (raw & mask(Button::A)) != 0U, pad.B = (raw & mask(Button::B)) != 0U;
    pad.X = (raw & mask(Button::X)) != 0U, pad.Y = (raw & mask(Button::Y)) != 0U;
    pad.L = (raw & mask(Button::L)) != 0U, pad.R = (raw & mask(Button::R)) != 0U;
    pad.ZL = rawZl;
    pad.Change = mUi.CurrentBar() == Play::Bar::Masks ? pad.L : pad.R;
    pad.Start = (pressed & mask(Button::Start)) != 0U && mUi.Current() == Play::Screen::Pause && mInPlay == 0U;
    pad.StickX = static_cast<float>(frame.Hid.CirclePadX) / kStick, pad.StickY = static_cast<float>(frame.Hid.CirclePadY) / kStick;
    mInPlay = 0U;
    const auto result = mUi.Update(pad, mState);
    if (result.Hold && result.Hold->Mask) {
      if (!PutOnButton(memory, kMaskButton, *result.Hold)) return false;
      mMaskPress = kMaskSteps;
    } else if (result.Hold && !PutOnButton(memory, kItemButton, *result.Hold)) {
      return false;
    }
    if (!PlaySound(process, CueSound(result.Sound), returnAddress, error)) return false;
    if (result.Run != Play::Command::None) mUi.Close();
    if (result.Run == Play::Command::Notebook || result.Run == Play::Command::Map) {
      if (!OpenGameScreen(process, link.Play, result.Run == Play::Command::Map ? 5U : 2U, returnAddress, error)) return false;
    } else {
      outcome->Run = result.Run;
    }
    if (mUi.Current() == Play::Screen::None) mReleaseButtons = raw, mReleaseZl = rawZl, mReleaseZr = rawZr;
    buttons = 0U;
    frame.Hid.CirclePadX = frame.Hid.CirclePadY = 0;
    frame.Hid.TouchPressed = false;
    frame.CStick = {};
    Input::SetButtonHeld(frame, Input::Button::Zl, false);
    Input::SetButtonHeld(frame, Input::Button::Zr, false);
  }

  if (const bool low = mUi.Current() == Play::Screen::Pause; low != mMusicLow) {
    mMusicLow = low;
    // A save state is made with the music as it was.
    if (!FadeMusic(process, low, outcome->Run == Play::Command::SaveState, &mMusicVolumes, returnAddress, error)) return false;
  }

  if (link.Player != 0U && memory.IsMapped(link.Play + kCamera, 0x198U)) {
    struct Words {
      NativeA32Memory &Memory;
      std::uint32_t Read(std::uint32_t at) const { std::uint32_t value = 0U; Memory.Read32(at, &value); return value; }
      void Write(std::uint32_t at, std::uint32_t value) const { Memory.Write32(at, value); }
    } words{memory};
    if (Mm3dDekui::FormCamera::ShieldStaysLevel(words, link.Play + kCamera)) frame.Hid.GyroscopeDegreesPerSecond = {};
  }
  // The world stands still while a screen of ours is open. A hold that a save
  // state brought back is let go of as well.
  if (link.Player != 0U && memory.IsMapped(link.Play + kPauseFlags, 2U)) {
    const bool hold = mUi.Current() != Play::Screen::None;
    std::uint16_t now = 0U;
    if (memory.Read16(link.Play + kPauseFlags, &now) && ((now & kHeldByUs) != 0U) != hold)
      memory.Write16(link.Play + kPauseFlags, static_cast<std::uint16_t>(hold ? now | kHeldByUs : now & ~kHeldByUs));
    std::uint32_t owner = 0U;
    std::uint16_t held = 0U;
    if (memory.Read32(kWorldOwner, &owner) && owner != 0U && memory.IsMapped(owner + kWorldHeld, 2U) &&
        memory.Read16(owner + kWorldHeld, &held) && (hold ? held == 0U : held == kOurHold))
      memory.Write16(owner + kWorldHeld, hold ? kOurHold : 0U);
  }
  return true;
}

// ZL targets (the console's L) and raises the shield (its R), X strikes (B), B
// does what the word says (A) and rolls without one, Y puts away, A jumps, ZR
// uses the item (X). Held, B runs on faster out of the roll.
// Jump once more in the air: one of his own flips. It keeps the way the jump
// goes, so it reaches no further than the jump alone.
bool PlayRuntime::Flip(NativeA32Process &process, const Link &link, std::uint32_t returnAddress, std::string *error) {
  constexpr float kUsual = 2.0F / 3.0F, kTurned = 11.0F; // frames until he is upright again
  constexpr std::uint32_t kFlipping = 0x80000U;
  auto &memory = process.Memory();
  Reader read{memory};
  const auto number = [&](std::uint32_t field) { return std::bit_cast<float>(read.Word(link.Player + field)); };
  const auto flags = read.Word(link.Player + 0x11DB4U);
  const Airborne air{number(0x28U) - number(kGround), number(0x68U), number(0x74U) * kUsual, number(0x78U)};
  const bool atWall = (read.Half(link.Player + 0x94U) & 8U) != 0U;
  const auto speed = FlipSpeed(air, kTurned, kUsual);
  if (!read.Good || atWall || !speed || (flags & kFlipping) != 0U) return read.Good;

  const std::uint32_t flip = mFlips++ & 1U;
  const auto from = read.Half(link.Player + 0x11ED0U); // the height a fall is measured from
  auto state = process.PrimaryThreadState();
  state.r[0] = link.Play, state.r[1] = link.Player, state.r[2] = read.Word(kFlips + flip * 16U), state.r[3] = kFlipVoice;
  state.vfp[0] = read.Word(link.Player + 0x68U);
  if (!read.Good || !process.InvokeFunctionWithState(kStartJump, state, returnAddress, error)) return false;
  return memory.Write16(link.Player + 0x11ED0U, from) && memory.Write16(link.Player + 0x11E4EU, 0xFFFFU) &&
         memory.Write8(link.Player + 0x11E4CU, static_cast<std::uint8_t>(kFirstFlip + flip)) &&
         memory.Write32(link.Player + 0x11DB4U, read.Word(link.Player + 0x11DB4U) | kFlipping) &&
         memory.Write32(link.Player + 0x380U, std::bit_cast<std::uint32_t>(*speed));
}

bool PlayRuntime::Move(NativeA32Process &process, NativeA32InputFrame &frame, const Link &link, std::uint32_t raw, std::uint32_t fresh,
                       std::uint32_t returnAddress, std::string *error) {
  namespace Input = ThreeDsRecomp::Input;
  const auto mask = [](Button button) { return NativeA32HidButtonMask(button); };
  auto &buttons = frame.Hid.Buttons;
  constexpr std::uint32_t kPatience = 8U, kShieldAfter = 4U, kShieldDown = 12U, kLowering = 5U, kSwing = 6U;
  const bool target = Input::IsButtonHeld(frame, Input::Button::Zl), use = Input::IsButtonHeld(frame, Input::Button::Zr);
  const bool guarding = link.Guarding || target;
  const bool rolls = link.Shape == Form::Human || link.Shape == Form::FierceDeity || link.Shape == Form::Zora;
  const bool wordless = link.Word == kNone || link.Word == kAttack || link.Word == kHop || link.Word == kPutAway || link.Word == kRoll;
  const bool forB = !wordless || (!rolls && link.Word != kPutAway) || !link.OnFoot;

  const bool roll = (fresh & mask(Button::B)) != 0U && !forB;
  const bool jump = (fresh & mask(Button::A)) != 0U && !guarding && !link.Swimming;
  mMoveButtons &= raw;
  if (link.OnFoot && (jump || roll)) {
    mMoveAsked = kPatience, mAskedRoll = roll;
    mMoveButtons |= mask(roll ? Button::B : Button::A);
  }
  if (link.Jumping && jump) {
    mMoveButtons |= mask(Button::A);
    if (!Flip(process, link, returnAddress, error)) return false;
  }
  const bool held = (mMoveButtons & mask(Button::B)) != 0U;
  mSprint = mSprint && held;
  if (held && !mSprint && mAskedRoll && link.OnFoot) mMoveAsked = kPatience;
  if (mMoveAsked != 0U) {
    --mMoveAsked;
    if (!link.OnFoot || (guarding && !mAskedRoll)) {
      mMoveAsked = 0U;
    } else if (link.Free) {
      mMoveAsked = 0U;
      if (mAskedRoll) {
        auto state = process.PrimaryThreadState();
        state.r[0] = link.Play, state.r[1] = link.Player, state.r[2] = 1U;
        state.vfp[0] = 0U;
        if (!process.InvokeFunctionWithState(kPlayerRoll, state, returnAddress, error)) return false;
        mSprint = held;
      } else {
        const std::array<std::uint32_t, 3> arguments{link.Play, link.Player, 0U};
        if (!process.InvokeFunction(kPlayerJump, arguments, returnAddress, error)) return false;
      }
    }
  }

  // From behind the shield the arm is lowered first and swings then.
  if ((fresh & mask(Button::X)) != 0U && mTargetHeld > kShieldAfter && mShieldDown == 0U) mStrike = kLowering + kSwing;
  const bool lowering = mStrike > kSwing;
  const bool strike = !lowering && ((buttons & mask(Button::X)) != 0U || mStrike != 0U);
  if (mStrike != 0U) --mStrike;
  mDoes = (raw & mask(Button::B)) != 0U && (mDoes || (forB && (fresh & mask(Button::B)) != 0U));
  const bool putAway = link.Word == kPutAway && (buttons & mask(Button::Y)) != 0U;
  const bool leave = link.Aiming && !mDoes && (buttons & ~mMoveButtons & mask(Button::B)) != 0U;
  // Hops round a target, strokes and spurs stay the console's A.
  const bool still = guarding && link.OnFoot && link.Word != kHop && link.Word != kAttack;
  const bool own = !still && (buttons & ~mMoveButtons & mask(Button::A)) != 0U;
  mTargetHeld = target ? mTargetHeld + 1U : 0U;
  buttons &= ~(mask(Button::A) | mask(Button::B) | mask(Button::L) | mask(Button::R) | mask(Button::X) | mask(Button::Y) | mask(Button::Start));
  if (own || mDoes || putAway || mSprint) buttons |= mask(Button::A);
  if (strike || leave) buttons |= mask(Button::B);
  if (target) buttons |= mask(Button::L);
  if (use) buttons |= mask(Button::X);
  const bool stirs = std::hypot(static_cast<float>(frame.Hid.CirclePadX), static_cast<float>(frame.Hid.CirclePadY)) >
                         0.2F * static_cast<float>(Input::kNativeStickMaximum) ||
                     jump || roll || mMoveAsked != 0U;
  if (strike || lowering || (link.Holding && stirs) || link.Aiming || link.Swimming || use) mShieldDown = kShieldDown;
  else if (mShieldDown != 0U) --mShieldDown;
  if (mTargetHeld > kShieldAfter && mShieldDown == 0U) buttons |= mask(Button::R);
  Input::SetButtonHeld(frame, Input::Button::Zl, false);
  // The game's own ZR stays with the cross alone, for the Fierce Deity.
  Input::SetButtonHeld(frame, Input::Button::Zr, use && (buttons & mask(Button::DpadUp)) != 0U);
  return true;
}

void PlayRuntime::Append(std::vector<oot3d::ui::UiPrimitive> &output, const Play::Look &look, float width, float height,
                         bool hudVisible) const {
  if (hudVisible && mUi.Drawn() != Play::Screen::Pause && mHudAlpha > 0.0F) AppendSlots(output, look, width);
  if (mUi.Drawn() != Play::Screen::None) mUi.Append(output, mState, look, width, height);
}

void PlayRuntime::AppendSlots(std::vector<oot3d::ui::UiPrimitive> &output, const Play::Look &look, float width) const {
  using Menu::TextAlign;
  constexpr float kPrompt = 9.0F, kTop = 19.0F;
  const float alpha = mHudAlpha;
  const Menu::Palette palette;
  const auto text = [&](float x, float baseline, float size, const std::string &label, TextAlign align, oot3d::ui::UiColor color) {
    color.alpha *= alpha;
    Menu::AppendText(output, Menu::Draw::Lettering(size, color, palette, align, 14U), x, baseline, label);
  };
  const auto prompt = [&](Play::Control control) -> const std::string & { return look.Prompts[static_cast<std::size_t>(control)]; };
  const auto slot = [&](float right, float size, std::uint8_t item, const std::string &change, const std::string &use, float shown = 1.0F) {
    const float left = right - size, middle = right - size * 0.5F;
    Menu::Draw::SquareSlot(output, {left, kTop, size, size}, Menu::kDp, false, 12U, 0.92F * alpha);
    text(middle, kTop - 3.4F, kPrompt, change, TextAlign::Center, palette.Text);
    const float beside = Menu::MeasureText(Menu::FontStyle::Heading, kPrompt, change) * 0.5F + 1.6F;
    for (const float side : {-1.0F, 1.0F})
      for (int mark = 0; mark < 2; ++mark) {
        const float at = middle + side * (beside + 0.9F + 3.2F * static_cast<float>(mark));
        Menu::Draw::Quad(output, {at - 0.9F, kTop - 7.4F, 1.8F, 1.8F}, {1.0F, 1.0F, 1.0F, alpha * (mark == 0 ? 0.75F : 0.45F)}, 13U);
      }
    if (!use.empty()) text(middle, kTop + size + 9.4F, kPrompt, use, TextAlign::Center, palette.Text);
    const auto place = item == kNoItem ? std::nullopt : IconPlace(item);
    if (!place) return;
    oot3d::ui::UiPrimitive icon;
    icon.subsystem = oot3d::ui::UiSubsystem::GameplayHud;
    icon.role = oot3d::ui::UiPrimitiveRole::AssignedItem;
    icon.texture = look.ItemIcons;
    icon.destination = {left + 1.0F, kTop + 1.0F, size - 2.0F, size - 2.0F};
    icon.uv = {(*place)[0], (*place)[1], (*place)[2], (*place)[3]};
    icon.color.alpha = alpha * shown;
    icon.layer = 13U;
    output.push_back(icon);
  };
  const float right = width - 20.0F;
  slot(right, 24.0F, mState.HeldItem, prompt(Play::Control::ChangeItem), prompt(Play::Control::UseItem));
  if (std::any_of(mState.Masks.begin(), mState.Masks.end(), [](std::uint8_t mask) { return mask != kNoItem; }))
    {
      // Taken off, the last one stands there faintly: a short press puts it on.
      const auto last = mState.WornMask == kNoItem ? mUi.PreviousItem(mState, Play::Bar::Masks) : std::nullopt;
      slot(right - 36.0F, 20.0F, last ? last->Item : mState.WornMask, prompt(Play::Control::TabPrevious), {}, last ? 0.35F : 1.0F);
    }
  for (const auto &cell : mState.Game->Holdable(mState, Play::Bar::Items))
    if (cell.Equipped && cell.Count >= 0)
      text(right - 1.8F, kTop + 22.0F, 8.4F, std::to_string(cell.Count), TextAlign::Right,
           cell.Full ? Menu::MenuColor(0x7CF25A) : palette.Text);
}

} // namespace Oot3dNativeGame::Mm3dPlay
