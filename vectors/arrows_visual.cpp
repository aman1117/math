/// The two views of a vector, side by side in your terminal: on the left the list of numbers (what
/// the code sees), on the right the arrow (what we picture).
///
///   step 1  add and scale: fill a machine with tasks
///   step 2  length: three ways to measure one arrow, and clipping
///   step 3  the dot product: which machine fits a task?
///   step 4  turn an arrow and watch the dot product: why it measures alignment
///   step 5  projection: split an arrow into a part along and a part across
///   step 6  1,000 numbers: no picture any more, but the list works as before
///
///     ./run vectors/arrows_visual                       (press Enter to go to the next step)
///     ./run vectors/arrows_visual --web 5 --cache 0     another mix of tasks in step 1
#include <algorithm>
#include <cmath>
#include <numbers>

#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "vectors/random_vectors.hpp"

using namespace lab;

namespace {

using Paint = std::string (*)(std::string_view);
struct Vec2 {
    double x, y;
};
Vec2 operator+(Vec2 a, Vec2 b) { return {a.x + b.x, a.y + b.y}; }
Vec2 operator-(Vec2 a, Vec2 b) { return {a.x - b.x, a.y - b.y}; }
Vec2 operator*(double c, Vec2 a) { return {c * a.x, c * a.y}; }
double dot(Vec2 a, Vec2 b) { return a.x * b.x + a.y * b.y; }
double length(Vec2 a) { return std::sqrt(dot(a, a)); }
std::string number(double x) { return (x < 0 ? "−" : "") + f("{:.4g}", std::abs(x)); }
std::string list(Vec2 a) { return "(" + number(a.x) + ", " + number(a.y) + ")"; }
std::string two_decimals(double x) { return (x < 0 ? "−" : "") + f("{:.2f}", std::abs(x)); }

/// A drawing made of characters. (0, 0) is the bottom left corner.
class Picture {
  public:
    Picture(double width, double height, double chars_per_x, double rows_per_y)
        : sx_(chars_per_x),
          sy_(rows_per_y),
          cells_(static_cast<std::size_t>(std::lround(height * rows_per_y)) + 1,
                 std::vector<std::string>(static_cast<std::size_t>(std::lround(width * chars_per_x)) + 1, " ")) {}

    /// Write one character, `right` places to the right of the point (x, y).
    void put(double x, double y, const std::string& mark, long right = 0) {
        const long col = std::lround(x * sx_) + right, row = std::lround(y * sy_);
        if (row >= 0 && row < static_cast<long>(cells_.size()) && col >= 0 && col < static_cast<long>(cells_[0].size()))
            cells_[static_cast<std::size_t>(row)][static_cast<std::size_t>(col)] = mark;
    }
    void arrow(Vec2 from, Vec2 to, Paint paint) {
        const Vec2 way = to - from;
        const int steps = static_cast<int>(std::max({std::abs(way.x) * sx_, std::abs(way.y) * sy_, 1.0}));
        for (int k = 0; k < steps; ++k) put(from.x + way.x * k / steps, from.y + way.y * k / steps, paint("•"));
        static const std::vector<std::string> heads = {"→", "↗", "↑", "↖", "←", "↙", "↓", "↘"};
        const double turn = std::atan2(way.y, way.x) / (2 * std::numbers::pi) * 8;  // in eighths of a full turn
        put(to.x, to.y, paint(heads[static_cast<std::size_t>(std::lround(turn) + 8) % 8]));
    }
    void label(double x, double y, const std::string& text, Paint paint) {
        long k = 0;
        for (const std::string& c : utf8_chars(text)) put(x, y, paint(c), k++);
    }
    /// The rows from top to bottom, with a left and a bottom edge.
    std::vector<std::string> rows(const std::string& top = "", const std::string& right = "") const {
        std::vector<std::string> out;
        if (!top.empty()) out.push_back("┌ " + top);
        for (std::size_t r = cells_.size(); r-- > 0;) out.push_back("│" + join(cells_[r], ""));
        out.push_back("└" + repeat("─", static_cast<long long>(cells_[0].size())) + " " + right);
        return out;
    }

  private:
    double sx_, sy_;
    std::vector<std::vector<std::string>> cells_;
};

/// Characters that take up space: everything except colour codes.
std::size_t shown_width(const std::string& s) {
    std::string plain;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\033')
            while (i < s.size() && s[i] != 'm') ++i;
        else
            plain += s[i];
    }
    return utf8_len(plain);
}

void side_by_side(const std::vector<std::string>& left, const std::vector<std::string>& right) {
    const std::size_t width = 47;
    print("  {}{}", bold(ljust("THE LIST", width)), bold("THE ARROW"));
    for (std::size_t i = 0; i < std::max(left.size(), right.size()); ++i) {
        const std::string l = i < left.size() ? left[i] : "";
        print("  {}{}{}", l, repeat(" ", static_cast<long long>(width) - static_cast<long long>(shown_width(l))),
              i < right.size() ? right[i] : "");
    }
}

void next_step() {
    pause("\n  [Enter] next step ");
    print("\n{}\n", repeat("=", 86));
}

void step_fill(int web_tasks, int cache_tasks) {
    const Vec2 web{2, 2}, cache{1, 8}, machine{10, 24};
    print("STEP 1: a machine has 10 CPUs and 24 GiB free. A web task needs (2 CPUs, 2 GiB), a cache");
    const auto tasks = [](int n, const std::string& kind) { return f("{} {} task{}", n, kind, n == 1 ? "" : "s"); };
    print("task (1 CPU, 8 GiB). Your mix: {} and {}.\n", tasks(web_tasks, "web"), tasks(cache_tasks, "cache"));
    Picture picture(10, 24, 3, 0.5);
    Vec2 used{0, 0};
    int placed[2] = {0, 0};
    for (int k = 0; k < web_tasks + cache_tasks; ++k) {
        const bool is_web = k < web_tasks;
        const Vec2 next = used + (is_web ? web : cache);
        if (next.x > machine.x || next.y > machine.y) continue;
        picture.arrow(used, next, is_web ? cyan : yellow);
        used = next;
        ++placed[is_web ? 0 : 1];
    }
    const Vec2 rest = machine - used;
    const bool full = rest.x == 0 && rest.y == 0;
    side_by_side({f("web task     {}", cyan("(2, 2)")), f("cache task   {}", yellow("(1, 8)")), "",
                  f("{} · (2, 2) + {} · (1, 8)", placed[0], placed[1]), "",
                  "each entry on its own:", f("  CPUs  {}·2 + {}·1 = {:g}", placed[0], placed[1], used.x),
                  f("  GiB   {}·2 + {}·8 = {:g}", placed[0], placed[1], used.y), "",
                  f("left over: (10, 24) − {} = {}", list(used), full ? green(list(rest)) : red(list(rest))),
                  full                                              ? green("The machine is full.")
                  : placed[0] + placed[1] < web_tasks + cache_tasks ? "The other tasks do not fit any more."
                                                                    : "Something is left over."},
                 picture.rows("24 GiB", "10 CPUs"));
    print("\n  Adding lists entry by entry = walking along one arrow after the other.");
    if (!full) print("  Can you find the mix that ends exactly in the top right corner?");
}

void step_length() {
    const Vec2 v{3, 4};
    print("STEP 2: how large is the step (3, 4)?\n");
    Picture picture(6, 5, 5, 2);
    picture.arrow({0, 0}, {3, 0}, yellow);
    picture.arrow({3, 0}, {3, 4}, yellow);
    picture.arrow({0, 0}, v, cyan);
    picture.label(3.4, 2, "4 up", yellow);
    picture.label(0.9, 0.5, "3 right", yellow);
    picture.label(0.2, 3.5, "straight: 5", cyan);
    side_by_side(
        {f("along the streets  3 + 4 = {}", yellow("7")), f("straight           √(3² + 4²) = √25 = {}", cyan("5")),
         "largest entry      4", "", "Clip it to length 1: divide by 5.", "  (3, 4) / 5 = (0.6, 0.8)",
         "  √(0.36 + 0.64) = 1", "", "The direction is the same:", "  4/3 = 0.8/0.6"},
        picture.rows());
    print("\n  Why squares and a root? Pythagoras: the arrow is the long side of a right-angled triangle.");
}

void step_dot() {
    const Vec2 task{2, 1}, a{6, 2}, b{2, 6};
    print("STEP 3: a task needs 2 tenths of a machine's CPU and 1 tenth of its memory: (2, 1).");
    print("Machine A has (6, 2) tenths free, machine B (2, 6). Before you read on: which one would you take?\n");
    Picture picture(7, 6, 5, 2);
    picture.arrow({0, 0}, a, cyan);
    picture.arrow({0, 0}, b, yellow);
    picture.arrow({0, 0}, task, green);
    picture.label(6.4, 2, "A", cyan);
    picture.label(2.4, 6, "B", yellow);
    picture.label(1.4, 0, "task", green);
    side_by_side({f("task · A = 2·6 + 1·2 = {}", cyan(f("{:g}", dot(task, a)))),
                  f("task · B = 2·2 + 1·6 = {}", yellow(f("{:g}", dot(task, b)))), "",
                  "Both machines have 8 tenths free,", f("and both arrows have the length {:.2f}.", length(a)),
                  "Only the direction differs.", "", f("A after the task: {}", list(a - task)),
                  f("B after the task: {}", list(b - task)), "  5 tenths of memory, but no CPU left"},
                 picture.rows());
    print("\n  Multiply in pairs, add up. The larger number belongs to the arrow that points more the same way.");
}

void step_turn() {
    const Vec2 a{5, 0};
    print("STEP 4: why? Keep a = (5, 0). Turn b, which has the length 5 too, and measure how far");
    print("apart the two tips are.\n");
    print("  {:>6s} {:>15s} {:>9s} {:>25s}   {}", "angle", "b", "a · b", "(distance of the tips)²", "a · b as a bar");
    for (int angle = 0; angle <= 180; angle += 30) {
        const double t = angle * std::numbers::pi / 180;
        const Vec2 b{round_to(5 * std::cos(t), 6), round_to(5 * std::sin(t), 6)};
        const double v = dot(a, b), d = dot(a - b, a - b);
        const std::string drawn = v >= 0 ? repeat(" ", 12) + "│" + green(bar(v, 25, 12))
                                         : repeat(" ", 12 - std::lround(-v / 25 * 12)) + red(bar(-v, 25, 12)) + "│";
        const std::string twice = f(v < 0 ? "50 + 2 · {:.2f} = {:.2f}" : "50 − 2 · {:.2f} = {:.2f}", std::abs(v), d);
        print("  {:>5d}° {:>15s} {:>9s} {:>25s}   {}", angle, "(" + two_decimals(b.x) + ", " + two_decimals(b.y) + ")",
              two_decimals(v), twice, drawn);
    }
    print("\n  Multiply out (a − b)² entry by entry: the squared distance is 25 + 25 − 2 (a · b).");
    print("  The lengths are fixed. So a larger dot product means exactly this: the tips are closer together.");
    print("  At a right angle it is 0 (Pythagoras: 25 + 25 = 50). Beyond that it is negative.");
}

void step_project() {
    const Vec2 e{0.6, 0.8}, g{5, 0}, along = dot(g, e) * e, across = g - along;
    print("STEP 5: how much of g = (5, 0) goes in the direction of e = (0.6, 0.8)?\n");
    Picture picture(5.4, 3, 7, 3);
    picture.arrow(along, g, red);
    picture.arrow({0, 0}, along, cyan);
    picture.arrow({0, 0}, g, green);
    picture.label(5.2, 0, "g", green);
    picture.label(0, 1.7, "along: 3", cyan);
    picture.label(3.7, 1.7, "across: 4", red);
    side_by_side({f("g · e = 5·0.6 + 0·0.8 = {:g}", dot(g, e)), "", f("along   3 · e         = {}", cyan(list(along))),
                  f("across  g − 3 · e     = {}", red(list(across))), "", "right angle?",
                  "  3.2·0.6 − 2.4·0.8 = 1.92 − 1.92 = 0", "", "lengths: 3 and 4, together 5", "  3² + 4² = 5²"},
                 picture.rows());
    print("\n  The tip of the blue arrow is the point on the line of e that is closest to the tip of g.");
}

void step_many() {
    print("STEP 6: two random arrows with 1,000 numbers each.\n");
    Generator rng(1);
    const ArrD a = vectors::random_arrow(rng, 1000), b = vectors::random_arrow(rng, 1000);
    const double c = vectors::cosine(a, b);
    const auto start = [](const ArrD& v) {
        return f("({}, {}, {}, …)", two_decimals(v[0]), two_decimals(v[1]), two_decimals(v[2]));
    };
    side_by_side(
        {"a = " + start(a), "b = " + start(b), f("length of a = {:.1f}", norm(a)), f("length of b = {:.1f}", norm(b)),
         f("a · b = {:.1f}", lab::dot(a, b)), f("cos θ = {:.3f}", c), f("θ = {:.1f}°", vectors::degrees(c))},
        {"", "  nobody can draw this,", "  but every rule above was proved entry by",
         "  entry, for any number of entries"});
    print("\n  Almost a right angle! Try another pair, and it happens again. Is that luck?");
    print("  Predict first, then run  ./run vectors/high_dimensions");
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "The two views of a vector: a list of numbers and an arrow.");
    const i64 web = args.integer("--web", 4, "step 1: number of web tasks");
    const i64 cache = args.integer("--cache", 2, "step 1: number of cache tasks");
    args.done();
    if (std::min(web, cache) < 0 || std::max(web, cache) > 1000) {
        eprint("--web and --cache must be between 0 and 1,000");
        return 2;
    }
    step_fill(static_cast<int>(web), static_cast<int>(cache));
    next_step();
    step_length();
    next_step();
    step_dot();
    next_step();
    step_turn();
    next_step();
    step_project();
    next_step();
    step_many();
}
