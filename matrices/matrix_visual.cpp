/// Watch closed boxes turn into matrices, one step at a time.
///
///   step 1  test a box with the basis vectors and write down its table
///   step 2  predict any input from the table, and see two boxes where this fails
///   step 3  read the table backwards: costs travel from the outputs to the inputs
///   step 4  two boxes in a row: the rule for matrix products appears by itself
///   step 5  the order of the boxes matters
///   step 6  rows or columns: the same numbers, flipped
///   step 7  undo a box by elimination
///   step 8  a box that loses information: rank
///
///     ./run matrices/matrix_visual                         (press Enter to go to the next step)
///     ./run matrices/matrix_visual --views 7 --orders 3    another input for the shop
#include <cmath>
#include <functional>

#include "common/args.hpp"
#include "common/linalg.hpp"
#include "common/nd.hpp"
#include "common/term.hpp"
#include "common/text.hpp"

using namespace lab;

namespace {

using Box = std::function<ArrD(const ArrD&)>;

void next_step() {
    pause("\n  [Enter] next step ");
    print("\n{}\n", repeat("=", 78));
}

/// "(32, 18, 4)"
std::string shown(const ArrD& v) {
    std::vector<std::string> parts;
    for (const double x : v) parts.push_back(f("{:g}", x + 0.0));  // + 0.0 turns "-0" into "0"
    return "(" + join(parts, ", ") + ")";
}
std::string verdict(bool ok) { return ok ? green("✔") : red("✘"); }

/// A table with a name in front of every row and above every column.
void print_table(const ArrD& t, const std::vector<std::string>& rows, const std::vector<std::string>& columns) {
    std::string head = repeat(" ", 18);
    for (const std::string& c : columns) head += rjust(c, 12);
    print("{}", dim(head));
    for (i64 i = 0; i < t.dim(0); ++i) {
        std::string line = "     " + ljust(rows[static_cast<std::size_t>(i)], 13);
        for (i64 j = 0; j < t.dim(1); ++j) line += rjust(f("{:g}", t(i, j)), 12);
        print("{}", line);
    }
}

/// The table of a box with two inputs: one test per basis vector.
ArrD table_of(const Box& box) { return stack<double>({box(ArrD::of({1, 0})), box(ArrD::of({0, 1}))}); }

/// Print the equations [G | s] and eliminate, one row operation at a time.
void eliminate(ArrD m) {
    const auto show = [&](const std::string& what) {
        for (i64 i = 0; i < 2; ++i)
            print("     {:>4g} {:>4g}  │ {:>4g}      {}", m(i, 0), m(i, 1), m(i, 2), i == 0 ? what : "");
        print();
    };
    const auto subtract = [&](i64 to, i64 from, double k) {
        for (i64 j = 0; j < 3; ++j) m(to, j) -= k * m(from, j);
        show(f("row {} minus {:g} times row {}", to + 1, k, from + 1));
    };
    show("the two equations");
    subtract(1, 0, m(1, 0) / m(0, 0));
    if (m(1, 1) == 0) {
        print("  The second row is 0 = 0. It only repeated the first equation: {}.", red("a and b cannot be found"));
        return;
    }
    subtract(0, 1, m(0, 1) / m(1, 1));
    print("  Read off: {} and {}.", green(f("a = {:g}", m(0, 2) / m(0, 0))), green(f("b = {:g}", m(1, 2) / m(1, 1))));
}

/// The letter F after a matrix, drawn with two characters per unit of width. For every character we
/// go BACK through the matrix and look whether we land inside the letter.
std::vector<std::string> letter(const ArrD& M, double left, double right, double top) {
    const auto inside = [](double x, double y) {
        const int column = static_cast<int>(std::floor(x)), row = static_cast<int>(std::floor(y));
        return (column == 0 && row >= 0 && row < 5) || (row == 4 && (column == 1 || column == 2)) ||
               (row == 2 && column == 1);
    };
    const ArrD back = inverse(M);
    std::vector<std::string> lines;
    for (double y = top - 0.5; y > 0; y -= 1) {
        std::string line;
        for (double x = left + 0.25; x < right; x += 0.5) {
            const ArrD p = matmul(ArrD::of({x, y}), back);
            line += inside(p[0], p[1]) ? "█" : "·";
        }
        lines.push_back(line);
    }
    return lines;
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "A matrix as a function: from a closed box to a table, and what follows from it.");
    const double views = args.real("--views", 10, "page views per second");
    const double orders = args.real("--orders", 2, "orders per second");
    args.done();
    if (!(std::abs(views) <= 1e6 && std::abs(orders) <= 1e6)) {
        eprint("--views and --orders must be numbers up to 1,000,000");
        return 2;
    }
    const ArrD x = ArrD::of({views, orders});

    // The inside of the box. It is ordinary code; nothing in it says "matrix".
    const Box shop = [](const ArrD& in) {
        double cache = 0, database = 0, messages = 0;
        cache += 3 * in[0];
        database += in[0];  // what a page view does
        cache += in[1];
        database += 4 * in[1];
        messages += 2 * in[1];  // what an order does
        return ArrD::of({cache, database, messages});
    };
    const std::vector<std::string> traffic = {"page view", "order"}, operations = {"cache", "database", "messages"};

    print("STEP 1: a closed box. Page views and orders go in, the load of the backend comes out.\n");
    print("  You can ask it, but you cannot look inside. How many questions do you need until you");
    print("  know its answer for EVERY input?\n");
    print("     box(1, 0) = {}      one page view and nothing else", bold(shown(shop(ArrD::of({1, 0})))));
    print("     box(0, 1) = {}      one order and nothing else\n", bold(shown(shop(ArrD::of({0, 1})))));
    const ArrD A = table_of(shop);
    print("  Two questions are enough. Write the two answers under each other:\n");
    print_table(A, traffic, operations);
    print("\n  This table is the {} of the box. Row i is the answer to test input i.", bold("matrix"));
    next_step();

    print("STEP 2: predict box{} from the table, without asking.\n", shown(x));
    print("     {:>4g} × {} = {}", views, shown(A.row(0)), shown(A.row(0) * views));
    print("     {:>4g} × {} = {}", orders, shown(A.row(1)), shown(A.row(1) * orders));
    const ArrD load = matmul(x, A);
    print("     added up         = {}", bold(shown(load)));
    print("     the box says       {}   {}\n", shown(shop(x)), verdict(allclose(load, shop(x))));
    print("  Why does it work? {} = {:g}·(1, 0) + {:g}·(0, 1), and the box respects adding and scaling.", shown(x),
          views, orders);
    print("  Not every box does. Two others:\n");
    const Box checks = [&](const ArrD& in) { return shop(in) + ArrD::of({5, 0, 0}); };
    const Box limited = [&](const ArrD& in) {
        ArrD out = shop(in);
        out[1] = std::min(out[1], 15.0);
        return out;
    };
    for (const auto& [name, box] :
         {std::pair<std::string, Box>{"with health checks (always 5 more cache reads)", checks},
          {"with a limit (at most 15 database reads)", limited}}) {
        const ArrD guess = matmul(x, table_of(box));
        print("     {}:", name);
        print("        predicted {}, the box says {}   {}", shown(guess), shown(box(x)),
              verdict(allclose(guess, box(x))));
    }
    const ArrD b = checks(ArrD::of({0, 0})), W = table_of(checks) - b, repaired = matmul(x, W) + b;
    print("\n  The first box can be saved: ask box(0, 0) = {} and subtract it from the other answers.", shown(b));
    print("     x W + b = {}   {}   A table plus a shift is called affine.", shown(repaired),
          verdict(allclose(repaired, checks(x))));
    print("  The second box has a bend at 15. No table gives the right answer for every input.");
    if (shop(x)[1] <= 15) print("  (Your input stays below the limit. Try --orders 5.)");
    next_step();

    print("STEP 3: read the same table backwards. A cache read costs 1 ms of CPU, a database read 2 ms,");
    print("  a message 1 ms. What does one page view cost, and what does one order cost?\n");
    const ArrD cost = ArrD::of({1, 2, 1}), back = matmul(A, cost);
    for (i64 i = 0; i < 2; ++i)
        print("     {:<10s} {:g}·1 + {:g}·2 + {:g}·1 = {} ms", traffic[static_cast<std::size_t>(i)], A(i, 0), A(i, 1),
              A(i, 2), bold(f("{:g}", back[i])));
    print("\n  Traffic goes forwards through the table, costs go backwards. Both ways give the same total:");
    print("     forwards:   load × cost per operation  = {:g} ms", dot(load, cost));
    print("     backwards:  traffic × cost per request = {:g} ms", dot(x, back));
    print("  Backpropagation does the same. There the \"cost\" of a number is the slope of the loss.");
    next_step();

    print("STEP 4: a second box turns operations into resources.\n");
    const ArrD B = ArrD::of({{1, 0}, {2, 3}, {1, 1}});
    print_table(B, operations, {"CPU (ms)", "disk"});
    print("\n  Which table goes from traffic to resources directly? Ask the two test inputs again and");
    print("  follow them through BOTH boxes:\n");
    for (i64 i = 0; i < 2; ++i)
        print("     {} → {} → {}", shown(eye(2).row(i)), shown(A.row(i)), bold(shown(matmul(A.row(i), B))));
    const ArrD P = matmul(A, B);
    print("\n  These two answers are the rows of the new table. It is called the product AB:\n");
    print_table(P, traffic, {"CPU (ms)", "disk"});
    print("\n  Look at one cell, order → CPU. Three paths lead there. Multiply along each path, then add:");
    for (i64 k = 0; k < 3; ++k)
        print("     order → {:<10s} → CPU    {:g} × {:g} = {:g}", operations[static_cast<std::size_t>(k)], A(1, k),
              B(k, 0), A(1, k) * B(k, 0));
    print("     {}", bold(f("row 2 of A times column 1 of B = {:g}", P(1, 0))));
    print("  Nobody had to invent \"row times column\". It is what one box after the other does.");
    print("  Check with {}: two steps give {}, one step gives {}   {}", shown(x), shown(matmul(load, B)),
          shown(matmul(x, P)), verdict(allclose(matmul(load, B), matmul(x, P))));
    next_step();

    print("STEP 5: does the order of two boxes matter? S makes everything twice as wide. T turns it to");
    print("  the left by a quarter turn. Before you look: is the letter F the same both times?\n");
    const ArrD S = ArrD::of({{2, 0}, {0, 1}}), T = ArrD::of({{0, 1}, {-1, 0}});
    const auto before = letter(eye(2), 0, 3, 6), st = letter(matmul(S, T), -5, 0, 6),
               ts = letter(matmul(T, S), -10, 0, 6);
    print("     before        first S, then T    first T, then S");
    for (std::size_t i = 0; i < before.size(); ++i)
        print("     {}        {}         {}", before[i], blue(st[i]), yellow(ts[i]));
    print("\n     ST = {} / {}          TS = {} / {}", shown(matmul(S, T).row(0)), shown(matmul(S, T).row(1)),
          shown(matmul(T, S).row(0)), shown(matmul(T, S).row(1)));
    print("  The order of the matrices is the order of the steps.");
    next_step();

    print("STEP 6: many books and papers write vectors as columns. It is the same calculation, flipped.\n");
    print("     rows:      x A   = {}", shown(matmul(x, A)));
    print("     columns:   Aᵀ xᵀ =");
    const ArrD At = A.t(), y = matmul(At, x);
    for (i64 i = 0; i < 3; ++i)
        print("        │ {:>2g} {:>2g} │ {}   │ {:>3g} │", At(i, 0), At(i, 1),
              i < 2 ? f("│ {:>3g} │", x[i]) : "       ", y[i]);
    print("\n  Two steps in the row style are x A B, read from left to right. In the column style they");
    print("  are Bᵀ Aᵀ xᵀ, read from right to left. To translate: flip every matrix, turn the order around.");
    next_step();

    print("STEP 7: undo a box. Two disks are left. One holds a + b = 10, the other a + 2b = 17.\n");
    eliminate(ArrD::of({{1, 1, 10}, {1, 2, 17}}));
    print("\n  Now a worse design. The second disk holds 2a + 2b = 20.\n");
    eliminate(ArrD::of({{1, 1, 10}, {2, 2, 20}}));
    print(
        "\n  One number tells the difference before you start, the determinant: 1·2 − 1·1 = {:g} and 1·2 − 1·2 = {:g}.",
        det(ArrD::of({{1, 1}, {1, 2}})), det(ArrD::of({{1, 1}, {2, 2}})));
    next_step();

    print("STEP 8: a box that loses information. It squeezes 3 numbers into 1 and spreads them again.\n");
    const ArrD down({3, 1}, {1, 2, -1}), up({1, 3}, {3, 1, 2}), narrow = matmul(down, up);
    print_table(narrow, {"input 1", "input 2", "input 3"}, {"out 1", "out 2", "out 3"});
    print("\n  Nine numbers and no zero. It looks like a full table. But every row is a multiple of {}:",
          shown(up.row(0)));
    for (const ArrD& in : {ArrD::of({2, 0, 0}), ArrD::of({0, 1, 0}), ArrD::of({1, 1, 1})})
        print("     box{} = {}", shown(in), bold(shown(matmul(in, narrow))));
    print("  Three different inputs, one output. Nobody can go back. The rank is {}: the number of",
          bold(f("{}", matrix_rank(narrow))));
    print("  directions that survive. A product never has a higher rank than its narrowest part.");
    print("\nNow read \"Matrix multiplication\" in matrices/README.md again and explain to someone why the");
    print("rule must be \"row times column\". For LoRA, which uses step 8 on purpose: ./run matrices/low_rank");
}
