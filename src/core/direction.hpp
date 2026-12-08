// Eight-direction movement (SPEC.md 3.2) and neighbour lookup.
//
// Direction numbers:
//     0 1 2
//     7 X 3
//     6 5 4
// Row grows downward, column grows to the right.
#pragma once

#include <array>
#include <vector>

#include "core/constants.hpp"

namespace ecosim {

struct Cell {
  int row;
  int col;
};

constexpr int kDirectionCount = 8;

// Index = direction number from the spec.
constexpr std::array<Cell, kDirectionCount> kDirectionOffsets = {{
    {-1, -1},  // 0
    {-1, 0},   // 1
    {-1, 1},   // 2
    {0, 1},    // 3
    {1, 1},    // 4
    {1, 0},    // 5
    {1, -1},   // 6
    {0, -1},   // 7
}};

inline bool InBounds(int row, int col) {
  return row >= 0 && row < kRows && col >= 0 && col < kCols;
}

// In-bounds neighbours of (row, col), always listed in direction order 0..7.
// The fixed order matters: random choices index into this list, so the order
// must not change if results are to stay reproducible.
inline std::vector<Cell> Neighbors(int row, int col) {
  std::vector<Cell> result;
  result.reserve(kDirectionCount);
  for (const Cell& offset : kDirectionOffsets) {
    const int r = row + offset.row;
    const int c = col + offset.col;
    if (InBounds(r, c)) {
      result.push_back({r, c});
    }
  }
  return result;
}

}  // namespace ecosim
