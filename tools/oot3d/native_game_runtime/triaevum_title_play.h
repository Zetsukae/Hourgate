#pragma once

// The play screens of a title that brings its own (TitleSession::PlayUi): the
// session gives it the pad before the guest's refresh and asks for its drawing
// once per presented frame. Ocarina of Time's are wired into the session.

#include "oot3d_play_cinematic.h"
#include "oot3d_play_ui.h"
#include "oot3d_item_model_view.h"

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace Oot3dNativeGame {

class NativeA32Memory;
class NativeA32Process;
struct NativeA32InputFrame;

class TitlePlayUi {
public:
  // Reads a file of the game by its directory's name and its own.
  using FileReader = std::function<std::vector<std::uint8_t>(const std::string &directory, const std::string &name)>;

  struct Outcome {
    Play::Command Run = Play::Command::None; // what the session itself does
  };
  bool HasState = false; // a save state to load; the session keeps it

  virtual ~TitlePlayUi() = default;
  virtual void Load(FileReader read, std::uint8_t systemLanguage) = 0;
  // Before the first picture is drawn: the title's own sheets, enlarged by the
  // renderer. `plates` is the menus' painted sheet of message boxes.
  virtual void Prepare(FileReader read, std::uint8_t systemLanguage, std::function<std::vector<std::uint8_t>()> plates) = 0;
  virtual bool Update(NativeA32Process &process, NativeA32InputFrame &frame, std::uint32_t returnAddress,
                      Outcome *outcome, std::string *error) = 0;
  // The scene that runs, before Update.
  [[nodiscard]] virtual Play::Cinematic Cinematic(NativeA32Memory &memory) const = 0;
  // Nothing of the game can be seen for now.
  virtual void HideScene(bool hidden) = 0;
  // A hidden scene goes on to where the next thing happens in it. Not while a
  // text is open.
  virtual void LeaveOutFrames(NativeA32Memory &memory) = 0;
  virtual void Advance(float seconds) = 0;
  // The pause menu fills the picture: no native HUD under it.
  [[nodiscard]] virtual bool Paused() const = 0;
  [[nodiscard]] virtual std::optional<std::uint8_t> DescribedItem() const = 0;
  // Fills in the pictures, words and models; the prompts are the session's.
  virtual void CompleteLook(Play::Look &look) const = 0;
  // The models of an item, for the drawing thread.
  [[nodiscard]] virtual Play::ItemModelView::Loaded Models(std::uint8_t item) const = 0;
  // Its sheet of pictures, by this name.
  [[nodiscard]] virtual std::string Texture() const = 0;
  virtual bool Resolve(oot3d::ui::UiTexturePixels &pixels) = 0;
  virtual void Append(std::vector<oot3d::ui::UiPrimitive> &output, const Play::Look &look, float width, float height,
                      bool hudVisible) const = 0;
};

} // namespace Oot3dNativeGame
