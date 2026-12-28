/// What rank does a fine-tuning update have, and what rank does it need?
///
/// A linear layer learns a new task from a few noisy examples. The task needs a change of a low rank
/// (4, unless you say otherwise). First the full fine-tune: all weights are free. Is its update
/// low-rank? Then two ways to use only r directions:
///   - copy    take the finished update and keep its r largest singular values (the closest copy)
///   - LoRA    train A and B with r numbers in the middle from the start
///
/// Predict before you run it: which r gives the smallest error on new data?
///
///     ./run eigen_svd/update_rank
///     ./run eigen_svd/update_rank --noise 0.2                   almost no noise: what happens to the tail?
///     ./run eigen_svd/update_rank --needed 1 --examples 80      little data: is a copy as good as LoRA?
#include <set>

#include "common/args.hpp"
#include "common/term.hpp"
#include "eigen_svd/fine_tune.hpp"

using namespace eigen_svd;

namespace {

/// Three digits after the point, or a power of ten if the error is very small or very large.
std::string shown(double error) { return f(error >= 0.01 && error < 1e5 ? "{:.3f}" : "{:.2e}", error); }

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "The rank of a fine-tuning update: what it has and what it needs.");
    Task task;
    task.needed = args.integer("--needed", 4, "the rank of the change that the task needs");
    task.examples = args.integer("--examples", 200, "training examples (80 to 100,000)");
    task.noise = args.real("--noise", 1, "standard deviation of the noise in every output (at least 0.01)");
    task.seed = static_cast<u64>(args.integer("--seed", 0, "another seed gives another task"));
    args.done();
    if (task.needed < 1 || task.needed > task.outputs || task.examples < 80 || task.examples > 100000 ||
        task.noise < 0.01) {
        eprint("--needed must be between 1 and {}, --examples between 80 and 100,000, --noise at least 0.01",
               task.outputs);
        return 2;
    }
    const FineTune tune(task);
    const ArrD update = tune.full_update(), singular = svd(update).S;
    const i64 all = task.outputs;

    print("A layer with {} inputs and {} outputs learns from {} examples (noise {:g}).", task.inputs, task.outputs,
          task.examples, task.noise);
    print("The task needs a change of rank {}. Training does not know that.\n", task.needed);

    print("1. The full fine-tune changes all {:,} weights. Its singular values, largest first:\n",
          task.inputs * task.outputs);
    for (const i64 k : {0, 1, 2, 3, 4, 5, 7, 11, 23, 47})
        print("     σ{:<3d} {:>5.2f}  {}", k + 1, singular[k],
              k < task.needed ? green(bar(singular[k], singular[0], 40)) : bar(singular[k], singular[0], 40));
    Generator rng(1);
    print("\n   Not one of them is 0, so the rank is {}. How many directions hold 90% of the squares?",
          matrix_rank(update));
    print("     the change that the task needs   {:>3d}", directions_for(svd(tune.needed()).S, 0.9));
    print("     the full update                  {:>3d}", directions_for(singular, 0.9));
    print("     random numbers, same shape       {:>3d}   (no direction is special)\n",
          directions_for(svd(randn(rng, update.shape())).S, 0.9));

    const double floor = task.noise * task.noise;
    print("2. The error on new examples, for r directions. The noise alone gives {:.3g}, and nobody can beat that.\n",
          floor);
    print("  {:>4s} | {:>8s} | {:>14s} | {:>10s} {:>10s}", "r", "numbers", "squares kept", "copy", "LoRA");
    print("  {:>4d} | {:>8d} | {:>14s} | {:>10s} {:>10s}   not trained at all", 0, 0, "",
          shown(tune.error_without_training()), "");
    std::set<i64> ranks = {1, 2, 4, 8, 16, 32, task.needed};
    double best = 1e300;
    i64 best_rank = 0;
    std::vector<std::string> rows;
    for (const i64 r : ranks) {
        const double copy = tune.error_on_new_data(best_copy(update, r)),
                     lora = tune.error_on_new_data(tune.lora_update(r));
        if (lora < best) {
            best = lora;
            best_rank = r;
        }
        rows.push_back(f("  {:>4d} | {:>8,} | {:>14.0%} | {:>10s} {:>10s}", r, r * (task.inputs + task.outputs),
                         share_kept(singular, r), shown(copy), shown(lora)));
    }
    std::size_t k = 0;
    for (const i64 r : ranks) print("{}{}", rows[k++], r == best_rank ? green("   ← smallest error") : "");
    print("  {:>4d} | {:>8,} | {:>14.0%} | {:>10s} {:>10s}   the full update", all, task.inputs * task.outputs, 1.0,
          shown(tune.error_on_new_data(update)), "");

    if (best >= tune.error_without_training()) {
        print(
            "\n   Here every update makes things worse than no training at all. {} examples are too few for this much",
            task.examples);
        print("   noise: the update learns mostly noise. Fewer directions do less harm. Try more examples.");
    } else if (best_rank < all) {
        print("\n   A small r misses a part of the task. A large r also learns the noise of the {} examples:",
              task.examples);
        print("   that is what fills the many small directions of the full update. So two sentences can be true");
        print("   at the same time: \"the full update has rank {}\" and \"{} direction{} {} best\".", all, best_rank,
              best_rank == 1 ? "" : "s", best_rank == 1 ? "is" : "are");
    } else {
        print(
            "\n   This task needs all {} directions, and the {} examples show them clearly enough. LoRA with a small r",
            all, task.examples);
        print("   misses a part of the task, however long it is trained.");
    }
    print("\n   This is a model with one linear layer. For a real language model see the ml repo, finetuning/.");
}
