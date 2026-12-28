/// How many files must a query open? Every file stores the smallest and the largest value inside it.
/// A query for lo <= x <= hi may skip a file when the two intervals do not overlap. Skipping never
/// loses a row. How much it saves depends only on how the rows are spread over the files.
///
///     ./run sets_orders/skip_files
///     ./run sets_orders/skip_files --files 500 --width 5 --mess 30
#include <algorithm>

#include "common/args.hpp"
#include "common/random.hpp"
#include "common/term.hpp"

using namespace lab;

namespace {

struct File {
    double min, max;
    std::vector<double> rows;
};

/// Cut the rows into files, in the order in which they are given.
std::vector<File> cut(const std::vector<double>& rows, int files) {
    std::vector<File> out;
    const i64 n = std::ssize(rows);
    for (i64 k = 0; k < files; ++k) {
        const std::vector<double> part(rows.begin() + n * k / files, rows.begin() + n * (k + 1) / files);
        if (!part.empty())
            out.push_back(
                {*std::min_element(part.begin(), part.end()), *std::max_element(part.begin(), part.end()), part});
    }
    return out;
}

/// The rows, sorted by a value that is wrong by up to `mess`: 0 sorts them perfectly.
std::vector<double> almost_sorted(const std::vector<double>& rows, double mess, Random& rng) {
    std::vector<std::pair<double, double>> keyed;
    for (const double x : rows) keyed.push_back({x + rng.uniform(-mess, mess), x});
    std::sort(keyed.begin(), keyed.end());
    std::vector<double> out;
    for (const auto& [key, x] : keyed) out.push_back(x);
    return out;
}

i64 matches(const std::vector<double>& rows, double lo, double hi) {
    return std::count_if(rows.begin(), rows.end(), [&](double x) { return lo <= x && x <= hi; });
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Skipping files with their smallest and largest value.");
    const i64 n_rows = args.integer("--rows", 40000, "rows, with values between 0 and 1000");
    const i64 files_wanted = args.integer("--files", 200, "files the rows are cut into (at most one per row)");
    const double width = args.real("--width", 20, "width of the queried range (0 to 1000)");
    const double mess = args.real("--mess", 10, "how far a value may be from its place in the second layout");
    const i64 queries = args.integer("--queries", 300, "random queries per layout");
    args.done();
    if (n_rows < 1 || n_rows > 5000000 || files_wanted < 1 || !(width >= 0 && width <= 1000) || !(mess >= 0) ||
        queries < 1) {
        print(
            "--rows must be from 1 to 5,000,000, --files and --queries at least 1, --width from 0 to 1000, and --mess "
            "at least 0");
        return 2;
    }
    const int n_files = static_cast<int>(std::min(files_wanted, n_rows));
    Random rng(0);
    std::vector<double> rows(static_cast<std::size_t>(n_rows));
    for (double& x : rows) x = rng.uniform(0, 1000);

    print("{:,} rows with values from 0 to 1000 in {} files. A query asks for a range {:g} wide.\n", n_rows, n_files,
          width);
    print("  {:<34s} {:>14s} {:>8s} {:>12s}", "layout", "files opened", "share", "rows missed");
    const std::vector<std::pair<std::string, std::vector<double>>> layouts = {
        {"sorted", almost_sorted(rows, 0, rng)},
        {f("almost sorted (off by up to {:g})", mess), almost_sorted(rows, mess, rng)},
        {"in order of arrival (random)", rows}};
    for (const auto& [name, order] : layouts) {
        const std::vector<File> files = cut(order, n_files);
        double opened = 0;
        i64 missed = 0;
        for (i64 q = 0; q < queries; ++q) {
            const double lo = rng.uniform(0, 1000 - width), hi = lo + width;
            i64 found = 0;
            for (const File& file : files) {
                if (file.max < lo || hi < file.min) continue;  // no overlap: nothing in here can match
                ++opened;
                found += matches(file.rows, lo, hi);
            }
            missed += matches(rows, lo, hi) - found;
        }
        opened /= static_cast<double>(queries);
        const std::string share = f("{:>8.1%}", opened / static_cast<double>(files.size()));
        print("  {:<34s} {:>14.1f} {} {:>12d}", name, opened, opened * 2 < n_files ? green(share) : red(share), missed);
    }
    if (n_rows < 20 * n_files) {
        print("\n  Rows per file: {:.2g}. The fewer rows a file has, the shorter is its interval, so here even a",
              static_cast<double>(n_rows) / n_files);
        print("  random order skips files. Real files hold thousands of rows. Try fewer files.");
        return 0;
    }
    const double each = 1000.0 / n_files;
    print("\n  Sorted: a file covers {:g} of the values. The query covers {:g} / {:g} = {:g} files, and it usually",
          each, width, each, width / each);
    print("  begins in the middle of one, so it touches about one more: {:g}.",
          std::min<double>(n_files, width / each + 1));
    print("  Random: every file holds small and large values, so its interval is almost everything.");
    print("  The overlap test is correct in all three cases. Only the first two let it say no.");
}
