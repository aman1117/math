#pragma once
/// @file
/// The practice problems of every module, in study order.

#include "review/problem.hpp"

#include "notation/problems.hpp"
#include "units/problems.hpp"
#include "functions/problems.hpp"
#include "exponents_logs/problems.hpp"
#include "sequences_sums/problems.hpp"
#include "counting/problems.hpp"
#include "logic_proof/problems.hpp"
#include "sets_orders/problems.hpp"
#include "graphs/problems.hpp"
#include "complexity/problems.hpp"
#include "number_theory/problems.hpp"
#include "vectors/problems.hpp"
#include "matrices/problems.hpp"
#include "eigen_svd/problems.hpp"
#include "coding/problems.hpp"
#include "derivatives/problems.hpp"
#include "integrals/problems.hpp"
#include "backprop/problems.hpp"
#include "optimization/problems.hpp"
#include "probability/problems.hpp"
#include "expectation/problems.hpp"
#include "distributions/problems.hpp"
#include "averages_tails/problems.hpp"
#include "randomness/problems.hpp"
#include "stochastic/problems.hpp"
#include "queueing/problems.hpp"
#include "reliability/problems.hpp"
#include "statistics/problems.hpp"
#include "inference/problems.hpp"
#include "metrics/problems.hpp"
#include "information/problems.hpp"
#include "numerics/problems.hpp"
#include "sketches/problems.hpp"
#include "geometry/problems.hpp"
#include "signals/problems.hpp"
#include "decisions/problems.hpp"

namespace review {

struct Module {
    std::string name;
    std::vector<Kind> kinds;
};
inline std::vector<Module> all_modules() {
    return {
        {"notation", notation::problems()},
        {"units", units::problems()},
        {"functions", functions::problems()},
        {"exponents_logs", exponents_logs::problems()},
        {"sequences_sums", sequences_sums::problems()},
        {"counting", counting::problems()},
        {"logic_proof", logic_proof::problems()},
        {"sets_orders", sets_orders::problems()},
        {"graphs", graphs::problems()},
        {"complexity", complexity::problems()},
        {"number_theory", number_theory::problems()},
        {"vectors", vectors::problems()},
        {"matrices", matrices::problems()},
        {"eigen_svd", eigen_svd::problems()},
        {"coding", coding::problems()},
        {"derivatives", derivatives::problems()},
        {"integrals", integrals::problems()},
        {"backprop", backprop::problems()},
        {"optimization", optimization::problems()},
        {"probability", probability::problems()},
        {"expectation", expectation::problems()},
        {"distributions", distributions::problems()},
        {"averages_tails", averages_tails::problems()},
        {"randomness", randomness::problems()},
        {"stochastic", stochastic::problems()},
        {"queueing", queueing::problems()},
        {"reliability", reliability::problems()},
        {"statistics", statistics::problems()},
        {"inference", inference::problems()},
        {"metrics", metrics::problems()},
        {"information", information::problems()},
        {"numerics", numerics::problems()},
        {"sketches", sketches::problems()},
        {"geometry", geometry::problems()},
        {"signals", signals::problems()},
        {"decisions", decisions::problems()},
    };
}

}  // namespace review
