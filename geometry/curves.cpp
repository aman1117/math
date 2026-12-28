/// How many pieces of a sorted list does a square on the map need? Every piece is one seek on a disk
/// or one range scan in a database.
///
///   part 1  one square, three ways to number the cells: row by row, Z-order, Hilbert
///   part 2  the average over all places of the square: guess first, then compare with q and 2q
///   part 3  the size of the cells: few large cells read too much, many small ones need many seeks
///
///     ./run geometry/curves
///     ./run geometry/curves --x 3 --y 3 --side 2        a small square in the worst place
///     ./run geometry/curves --x 4 --y 0 --side 4        a square that fits the pattern
#include <cmath>
#include <iostream>

#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "geometry/geo.hpp"

using namespace lab;
using namespace geometry;

namespace {

const std::vector<std::pair<std::string, Curve>> ORDERS = {
    {"row by row", row_key}, {"Z-order", z_key}, {"Hilbert", hilbert_key}};

void one_square(Cell corner, int side, int bits) {
    const int cells = 1 << bits;
    print("PART 1: a map with {} × {} cells. You need the marked square, {} cell{} wide and high.\n", cells, cells,
          side, side == 1 ? "" : "s");
    std::string head = "  ";
    for (const auto& [name, key] : ORDERS) head += bold(ljust(name, static_cast<std::size_t>(4 * cells + 3)));
    print("{}", rstrip(head, " "));
    for (int y = cells - 1; y >= 0; --y) {
        std::string line = "  ";
        for (const auto& [name, key] : ORDERS) {
            for (int x = 0; x < cells; ++x) {
                const bool in = x >= corner.x && x < corner.x + side && y >= corner.y && y < corner.y + side;
                line += in ? red(f("{:>2d}* ", key({x, y}, bits))) : dim(f("{:>2d}  ", key({x, y}, bits)));
            }
            line += "   ";
        }
        print("{}", rstrip(line, " "));
    }
    print();
    for (const auto& [name, key] : ORDERS) {
        std::vector<std::string> parts;
        for (const auto& [lo, hi] : key_ranges(key, corner, side, side, bits))
            parts.push_back(lo == hi ? f("{}", lo) : f("{}-{}", lo, hi));
        print("  {:11s} {} piece{} {}", name, parts.size(), parts.size() == 1 ? ": " : "s:", bold(join(parts, ", ")));
    }
}

void all_places() {
    const int bits = 8;
    print("\nPART 2: now 256 × 256 cells and a q × q square at EVERY possible place. The average number of pieces:");
    if (stdin_is_terminal()) {
        std::cout << "  Guess first. For q = 16, how many pieces on the Z-order curve, and how many on Hilbert? "
                  << std::flush;
        std::string line;
        std::getline(std::cin, line);
    }
    print("\n  {:>6s} {:>10s} {:>10s} {:>14s} {:>14s}", "q", "Z-order", "Hilbert", "Z-order / q", "Hilbert / q");
    for (const int side : {1, 2, 4, 8, 16, 32}) {
        const double z = average_ranges(z_cell, side, bits), h = average_ranges(hilbert_cell, side, bits);
        print("  {:>6d} {:>10.2f} {:>10.2f} {:>14.2f} {:>14.2f}", side, z, h, z / side, h / side);
    }
    print("\n  The rule: number of pieces ≈ q × (average length of a step on the curve). Hilbert only makes");
    print("  steps of length 1. Half of the steps on the Z-order curve are jumps, and the average is 2.");
}

void size_of_the_cells() {
    print("\nPART 3: a square of 1 km × 1 km at a random place, covered with cells of different sizes.\n");
    print("  {:>10s} {:>12s} {:>20s} {:>10s} {:>10s}", "cell side", "cells to read", "area read / wanted", "Z-order",
          "Hilbert");
    for (const int m :
         {1, 2, 4, 8, 16}) {  // cells per kilometre; a square in general position touches m + 1 columns and m + 1 rows
        const int touched = m + 1;
        print("  {:>8g} m {:>12d} {:>19.2f}× {:>10.1f} {:>10.1f}", 1000.0 / m, touched * touched,
              static_cast<double>(touched * touched) / (m * m), average_ranges(z_cell, touched, 8),
              average_ranges(hilbert_cell, touched, 8));
    }
    print("\n  Large cells: few seeks, but you read up to 4 times as much as you need and throw the rest away.");
    print("  Small cells: little waste, but many seeks. A good index chooses something in between.");
    print("  Sorted row by row you cannot choose. The key of a real place has a fine row number, for");
    print("  example one row per metre. Then this square is always {} pieces, one per row.", bold("1,000"));
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "How many pieces of a sorted list does a square on the map need?");
    const i64 x = args.integer("--x", 2, "part 1: the left column of the square, 0 to 7");
    const i64 y = args.integer("--y", 1, "part 1: the bottom row of the square, 0 to 7");
    const i64 side = args.integer("--side", 3, "part 1: how many cells wide and high");
    args.done();
    const int bits = 3, cells = 1 << bits;
    if (side < 1 || side > cells || x < 0 || x > cells - side || y < 0 || y > cells - side) {
        eprint("The square needs a side of at least 1 and must lie inside the map: columns and rows are 0 to {}.",
               cells - 1);
        return 2;
    }
    one_square({static_cast<int>(x), static_cast<int>(y)}, static_cast<int>(side), bits);
    all_places();
    size_of_the_cells();
}
