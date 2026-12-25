#include "oot3d_message_layout.h"

#include <bit>
#include <cmath>
#include <cstdlib>
#include <iostream>

namespace {
using Oot3dNativeGame::MessageLayout;
using Oot3dNativeGame::NativeA32Memory;

void Require(bool condition, const char *message) {
  if (!condition) { std::cerr << message << '\n'; std::exit(1); }
}
constexpr std::uint32_t kWindow = 0x00700000U, kPlate = 0x00701000U, kArrow = 0x00702000U, kText = 0x00703000U, kChoice = 0x00704000U;
constexpr std::uint32_t kMesh = 0x00705000U, kCorners = 0x00706000U, kPlaces = 0x00708000U;

void Put(NativeA32Memory &memory, std::uint32_t address, std::uint32_t value) { Require(memory.Write32(address, value), "cannot write"); }
void Put(NativeA32Memory &memory, std::uint32_t address, float value) { Put(memory, address, std::bit_cast<std::uint32_t>(value)); }
float Get(NativeA32Memory &memory, std::uint32_t address) {
  std::uint32_t value = 0U;
  Require(memory.Read32(address, &value), "cannot read");
  return std::bit_cast<float>(value);
}
// An element at `address`, its renderer 0x100 further on.
void Element(NativeA32Memory &memory, std::uint32_t index, std::uint32_t address, std::uint32_t model, float x, float y) {
  Put(memory, kWindow + 0x524U + index * 4U, address);
  Put(memory, address + 0x64U, address + 0x100U);
  Require(memory.Write8(address + 0x6DU, 1U), "cannot show");
  Put(memory, address + 0x78U, model);
  const std::array<float, 12> matrix{1, 0, 0, x, 0, 1, 0, y, 0, 0, 1, 0};
  for (std::uint32_t i = 0; i < 12U; ++i) Put(memory, address + 0x10CU + i * 4U, matrix[i]);
}
void Letter(NativeA32Memory &memory, std::uint32_t index, float x, float y, float cell) {
  for (std::uint32_t corner = 0; corner < 4U; ++corner) {
    Put(memory, kCorners + index * 48U + corner * 12U, x + (corner >= 2U ? 16.0F : 0.0F));
    Put(memory, kCorners + index * 48U + corner * 12U + 4U, y + (corner % 2U != 0U ? 16.0F : 0.0F));
    Put(memory, kPlaces + index * 32U + corner * 8U, cell);
  }
}
float X(NativeA32Memory &memory, std::uint32_t letter) { return Get(memory, kCorners + letter * 48U); }
} // namespace

int main() {
  NativeA32Memory memory;
  std::string error;
  Require(memory.MapRegion({"messages", kWindow, 0x20000U, true}, &error), "cannot map");
  Require(memory.Write8(kWindow + 4U, 1U), "cannot open the window");
  Put(memory, kWindow + 0x934U, 0xFFFFFFFFU);
  Element(memory, 1U, kPlate, 1U, 200.0F, 195.0F);
  Element(memory, 2U, kArrow, 6U, 368.0F, 232.0F);
  Element(memory, 255U, kText, 255U, 56.0F, 195.0F);
  Put(memory, kText + 0x104U, kMesh);
  Put(memory, kMesh + 4U, kCorners);
  Put(memory, kMesh + 8U, kPlaces);
  // "abc" on the first line, two spaces and "de" on the second.
  constexpr std::uint32_t kLetters = 7U;
  Put(memory, kMesh + 0x10U, kLetters * 4U);
  Letter(memory, 0U, -2.0F, -16.0F, 0.1F);
  Letter(memory, 1U, 8.0F, -16.0F, 0.2F);
  Letter(memory, 2U, 15.0F, -16.0F, 0.3F);
  Letter(memory, 3U, -2.0F, 0.0F, 0.4F);
  Letter(memory, 4U, 3.0F, 0.0F, 0.4F);
  Letter(memory, 5U, 8.0F, 0.0F, 0.5F);
  Letter(memory, 6U, 18.0F, 0.0F, 0.6F);

  // Two copies for the GPU, one of them still empty.
  Put(memory, kMesh + 0x128U, 2U);
  Put(memory, kMesh + 0x1A0U, 0x0070C000U);
  Put(memory, kMesh + 0x1A4U, 0x0070E000U);

  MessageLayout layout;
  layout.Begin(memory, kWindow);
  Require(layout.Pending(), "the window was not laid out");
  // 0 to 24 wide, its middle at 144 from the text's own place.
  Require(X(memory, 0U) == 130.0F && X(memory, 2U) == 147.0F, "the first line is not centred");
  Require(X(memory, 5U) == 134.0F && X(memory, 6U) == 144.0F, "spaces in front of a line count as letters");
  Require(Get(memory, 0x0070C000U) == 130.0F && Get(memory, 0x0070E000U + 5U * 48U) == 134.0F, "the GPU reads other corners");
  Require(Get(memory, kPlate + 0x10CU) == 0.8F && Get(memory, kPlate + 0x118U) == 200.0F, "the box is not smaller in its place");
  Require(Get(memory, kArrow + 0x118U) == 200.0F && std::abs(Get(memory, kArrow + 0x128U) - 226.2F) < 0.01F,
          "the arrow is not on the middle of the lower edge");
  Require(std::abs(Get(memory, kText + 0x118U) - 84.8F) < 0.01F, "the letters do not follow the box");
  layout.End(memory);
  Require(!layout.Pending() && Get(memory, kPlate + 0x10CU) == 1.0F && Get(memory, kArrow + 0x118U) == 368.0F &&
              Get(memory, kText + 0x118U) == 56.0F,
          "the game's places were not put back");
  layout.Begin(memory, kWindow);
  Require(X(memory, 0U) == 130.0F && X(memory, 5U) == 134.0F, "centring twice moves the letters");
  // A draw that never ended is put right by the next.
  layout.Begin(memory, kWindow);
  layout.End(memory);
  Require(Get(memory, kPlate + 0x10CU) == 1.0F, "an unfinished draw shrinks the box again");

  // A choice's arrow goes with its line.
  Element(memory, 3U, kChoice, 7U, 50.0F, 203.0F);
  layout.Begin(memory, kWindow);
  const float line = 200.0F + (56.0F + 134.0F - 200.0F) * 0.8F;
  Require(Get(memory, kChoice + 0x118U) < line && Get(memory, kChoice + 0x118U) > line - 12.0F, "the choice's arrow is not at its line");
  layout.End(memory);

  // A button within a line goes along with it, also when it comes after the
  // letters were centred; an item's picture sits inside the end of the box.
  Element(memory, 20U, 0x0070A000U, 0x20U, 56.0F + 12.0F, 195.0F - 8.0F);
  constexpr std::uint32_t kPicture = 0x0070A400U;
  Put(memory, kWindow + 0x930U, kPicture);
  Put(memory, kWindow + 0x934U, 3U);
  Put(memory, kPicture + 8U, kPicture + 0x100U);
  Put(memory, kPicture + 0x104U, kPicture + 0x200U);
  Put(memory, kPicture + 0x204U, kPicture + 0x300U);
  for (std::uint32_t corner = 0; corner < 4U; ++corner) {
    Put(memory, kPicture + 0x300U + corner * 12U, corner % 2U == 0U ? 54.0F : 96.0F);
    Put(memory, kPicture + 0x304U + corner * 12U, corner < 2U ? 174.0F : 216.0F);
  }
  for (int again = 0; again < 2; ++again) {
    layout.Begin(memory, kWindow);
    Require(X(memory, 0U) == 130.0F, "a picture changes where the letters are");
    Require(std::abs(Get(memory, 0x0070A118U) - 213.0F) < 0.01F, "a button does not go along with its line");
    Require(std::abs(Get(memory, kPicture + 0x118U) + 75.0F * 0.8F - 95.0F) < 0.01F &&
                std::abs(Get(memory, kPicture + 0x128U) + 195.0F * 0.8F - 195.0F) < 0.01F, "the item's picture is not inside the box");
    Require(std::abs(Get(memory, kPlate + 0x10CU) - 0.864F) < 0.001F && Get(memory, kPlate + 0x120U) == 0.8F, "the box has no room for the picture");
    layout.End(memory);
  }
  // New letters in the same place are centred afresh.
  Letter(memory, 2U, 25.0F, -16.0F, 0.3F);
  Letter(memory, 0U, -2.0F, -16.0F, 0.1F);
  Letter(memory, 1U, 8.0F, -16.0F, 0.2F);
  layout.Begin(memory, kWindow);
  Require(X(memory, 0U) == 125.0F, "new letters were taken for the old ones");
  layout.End(memory);
  Put(memory, kWindow + 0x524U + 20U * 4U, 0U);
  Put(memory, kWindow + 0x934U, 0xFFFFFFFFU);

  // The green answers leave the box for buttons beside it, and come back whole.
  Require(memory.MapRegion({"messages", 0x005C2000U, 0x1000U, true}, &error), "cannot map the message");
  Require(memory.Write16(0x005C27B8U, 0x1016U), "cannot write");
  Put(memory, 0x005C27B0U, 7U);
  Put(memory, 0x005C283CU, 1U);
  Put(memory, kMesh + 0x0CU, 0x0070B000U);
  for (std::uint32_t letter = 0; letter < kLetters; ++letter)
    for (std::uint32_t part = 0; part < 4U; ++part) Put(memory, 0x0070B000U + letter * 64U + part * 4U, letter < 3U || part % 2U == 1U ? 1.0F : 0.3F);
  layout.Begin(memory, kWindow);
  layout.End(memory);
  Require(!layout.Choice(memory) && X(memory, 5U) == 134.0F, "a message without answers lost its green words");
  layout.AnswerWidth = [](std::uint16_t message) { return message == 0x1016U ? 120.0F : 0.0F; };
  for (int again = 0; again < 40; ++again) {
    layout.Begin(memory, kWindow);
    Require(X(memory, 5U) == 134.0F + 4096.0F && X(memory, 0U) == 125.0F, "the answers are still in the box");
    if (again == 39) Require(std::abs(Get(memory, kPlate + 0x118U) - 173.0F) < 0.1F, "the box does not make room for the answers");
    layout.End(memory);
  }
  const auto choice = layout.Choice(memory);
  Require(choice && choice->Message == 0x1016U && choice->Selected == 1U && std::abs(choice->Left - 276.0F) < 0.1F && choice->Middle == 195.0F,
          "the answers are not beside the box");
  Require(MessageLayout::Select(memory, 0U) && layout.Choice(memory)->Selected == 0U, "cannot point at an answer");
  Put(memory, 0x005C27B0U, 0U);
  Require(!layout.Choice(memory), "the answers stay after the talk");
  layout.AnswerWidth = nullptr;
  layout.Begin(memory, kWindow);
  Require(X(memory, 5U) == 134.0F && !layout.Choice(memory), "the letters did not come back");
  layout.End(memory);

  // The staff and its notes stay where the game has them.
  Element(memory, 9U, 0x0070A000U, 0x97U, 100.0F, 195.0F);
  layout.Begin(memory, kWindow);
  Require(!layout.Pending() && Get(memory, kPlate + 0x10CU) == 1.0F, "the ocarina's staff was moved");
  // Nor does a closed window or a broken pointer change anything.
  Require(memory.Write8(kWindow + 4U, 0U), "cannot close");
  layout.Begin(memory, kWindow);
  Require(!layout.Pending(), "a closed window was laid out");
  std::cout << "message layout tests passed\n";
}
