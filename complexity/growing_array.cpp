/// Two places where a rare and expensive step is cheap on average.
///
/// 1. An array that grows. When it is full, everything moves to a larger one. How much larger should
///    it be? Compare "1,000 places more" with "twice as large", and with your own factor.
/// 2. A log that is cleaned (Bitcask, LSM-trees, object stores). An overwritten record stays in the
///    file as garbage. As soon as a share d of the file is garbage, the living records are copied to a
///    new file. A small d keeps the file small, a large d saves copying.
///
///     ./run complexity/growing_array
///     ./run complexity/growing_array --items 5000000 --factor 1.2 --dead 0.9
#include <set>

#include "common/args.hpp"
#include "common/term.hpp"
#include "complexity/counted.hpp"

using namespace lab;
using namespace complexity;

namespace {

void row(const std::string& rule, const Growth& g, i64 items) {
    print("  {:<22s} {:>8,d} {:>16.2f} {:>18,d} {:>19.0%}", rule, g.moves,
          static_cast<double>(g.copied) / static_cast<double>(items), g.worst, g.empty);
}

/// What std::vector of this compiler does: watch its capacity while it grows.
Growth real_vector(i64 items) {
    Growth g;
    g.worst = 1;
    std::vector<char> v;
    for (i64 i = 0; i < items; ++i) {
        const auto room = v.capacity();
        v.push_back('x');
        if (v.capacity() == room || i == 0) continue;
        ++g.moves;
        g.copied += i;
        g.worst = i + 1;
        g.empty = 1 - static_cast<double>(i + 1) / static_cast<double>(v.capacity());
    }
    return g;
}

struct Cleaning {
    double written = 0;  ///< records written per new record, copies included
    double largest = 0;  ///< largest file, compared with the living records in it
};
/// `living` keys are overwritten again and again. Every new record makes one old record garbage.
Cleaning clean_at(double dead_share, i64 living, i64 writes) {
    i64 in_file = living, copied = 0, largest = living;
    for (i64 w = 0; w < writes; ++w) {
        ++in_file;
        largest = std::max(largest, in_file);
        if (static_cast<double>(in_file - living) >= dead_share * static_cast<double>(in_file)) {
            copied += living;
            in_file = living;
        }
    }
    return {1 + static_cast<double>(copied) / static_cast<double>(writes),
            static_cast<double>(largest) / static_cast<double>(living)};
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Rare expensive steps: growing an array, cleaning a log.");
    const i64 items = std::clamp<i64>(args.integer("--items", 1000000, "records that are appended (1 to 100 million)"),
                                      1, 100'000'000);
    const double factor = std::clamp(args.real("--factor", 1.1, "your own growth factor (1.01 to 1000)"), 1.01, 1000.0);
    const double dead = std::clamp(
        args.real("--dead", 0.25, "your own share of garbage that starts a cleaning (0.01 to 0.99)"), 0.01, 0.99);
    args.done();

    print("1. Append {:,} records one by one. A full array moves to a larger one.\n", items);
    print("  {:<22s} {:>8s} {:>16s} {:>18s} {:>19s}", "new size", "moves", "copies / record", "steps, worst one",
          "empty after a move");
    row("1,000 places more", append_all(items, [](i64 room) { return room + 1000; }), items);
    row(f("{:g} times (--factor)", factor),
        append_all(items, [&](i64 room) { return static_cast<i64>(static_cast<double>(room) * factor) + 1; }), items);
    row("1.5 times", append_all(items, [](i64 room) { return room + room / 2 + 1; }), items);
    row("2 times", append_all(items, twice), items);
    row("4 times", append_all(items, [](i64 room) { return 4 * room; }), items);
    row("std::vector here", real_vector(items), items);
    print("\n   A fixed number of places: twice the records, four times the copies. A fixed FACTOR: the");
    print("   copies per record stay below a fixed number, however many records you append. A larger");
    print("   factor copies less and leaves more memory empty. And look at the worst append: it copies");
    print("   all the records there are. The average is small, this one step is not.\n");

    print("2. A log with 10,000 living records, overwritten 1,000,000 times.\n");
    print("  {:>16s} | {:>18s} {:>10s} | {:>20s} {:>12s}", "clean when", "written / record", "1 / d",
          "largest file / live", "1 / (1 - d)");
    for (const double d : std::set<double>{0.1, 0.2, 0.5, 0.8, 0.9, dead}) {
        const Cleaning c = clean_at(d, 10000, 1000000);
        print("  {:>9.0%} garbage | {:>18.2f} {:>10.2f} | {:>20.2f} {:>12.2f}{}", d, c.written, 1 / d, c.largest,
              1 / (1 - d), d == dead ? "   (--dead)" : "");
    }
    print("\n   Cleaning often means a small file and many copies. Cleaning rarely means the opposite.");
    print("   At 50% each new record is written twice, and the file is at most twice as large as needed.");
}
