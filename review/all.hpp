#pragma once
/// @file
/// The practice problems of every module, in study order.

#include "review/problem.hpp"

#if __has_include("notation/problems.hpp")
#include "notation/problems.hpp"
#endif
#if __has_include("units/problems.hpp")
#include "units/problems.hpp"
#endif
#if __has_include("functions/problems.hpp")
#include "functions/problems.hpp"
#endif
#if __has_include("exponents_logs/problems.hpp")
#include "exponents_logs/problems.hpp"
#endif
#if __has_include("sequences_sums/problems.hpp")
#include "sequences_sums/problems.hpp"
#endif
#if __has_include("counting/problems.hpp")
#include "counting/problems.hpp"
#endif
#if __has_include("logic_proof/problems.hpp")
#include "logic_proof/problems.hpp"
#endif
#if __has_include("sets_orders/problems.hpp")
#include "sets_orders/problems.hpp"
#endif
#if __has_include("graphs/problems.hpp")
#include "graphs/problems.hpp"
#endif
#if __has_include("complexity/problems.hpp")
#include "complexity/problems.hpp"
#endif
#if __has_include("number_theory/problems.hpp")
#include "number_theory/problems.hpp"
#endif
#if __has_include("vectors/problems.hpp")
#include "vectors/problems.hpp"
#endif
#if __has_include("matrices/problems.hpp")
#include "matrices/problems.hpp"
#endif
#if __has_include("eigen_svd/problems.hpp")
#include "eigen_svd/problems.hpp"
#endif
#if __has_include("coding/problems.hpp")
#include "coding/problems.hpp"
#endif
#if __has_include("derivatives/problems.hpp")
#include "derivatives/problems.hpp"
#endif
#if __has_include("integrals/problems.hpp")
#include "integrals/problems.hpp"
#endif
#if __has_include("backprop/problems.hpp")
#include "backprop/problems.hpp"
#endif
#if __has_include("optimization/problems.hpp")
#include "optimization/problems.hpp"
#endif
#if __has_include("probability/problems.hpp")
#include "probability/problems.hpp"
#endif
#if __has_include("expectation/problems.hpp")
#include "expectation/problems.hpp"
#endif
#if __has_include("distributions/problems.hpp")
#include "distributions/problems.hpp"
#endif
#if __has_include("averages_tails/problems.hpp")
#include "averages_tails/problems.hpp"
#endif
#if __has_include("randomness/problems.hpp")
#include "randomness/problems.hpp"
#endif
#if __has_include("stochastic/problems.hpp")
#include "stochastic/problems.hpp"
#endif
#if __has_include("queueing/problems.hpp")
#include "queueing/problems.hpp"
#endif
#if __has_include("reliability/problems.hpp")
#include "reliability/problems.hpp"
#endif
#if __has_include("statistics/problems.hpp")
#include "statistics/problems.hpp"
#endif
#if __has_include("inference/problems.hpp")
#include "inference/problems.hpp"
#endif
#if __has_include("metrics/problems.hpp")
#include "metrics/problems.hpp"
#endif
#if __has_include("information/problems.hpp")
#include "information/problems.hpp"
#endif
#if __has_include("numerics/problems.hpp")
#include "numerics/problems.hpp"
#endif
#if __has_include("sketches/problems.hpp")
#include "sketches/problems.hpp"
#endif
#if __has_include("geometry/problems.hpp")
#include "geometry/problems.hpp"
#endif
#if __has_include("signals/problems.hpp")
#include "signals/problems.hpp"
#endif
#if __has_include("decisions/problems.hpp")
#include "decisions/problems.hpp"
#endif

namespace review {

struct Module {
    std::string name;
    std::vector<Kind> kinds;
};
inline std::vector<Module> all_modules() {
    return {
#if __has_include("notation/problems.hpp")
        {"notation", notation::problems()},
#endif
#if __has_include("units/problems.hpp")
        {"units", units::problems()},
#endif
#if __has_include("functions/problems.hpp")
        {"functions", functions::problems()},
#endif
#if __has_include("exponents_logs/problems.hpp")
        {"exponents_logs", exponents_logs::problems()},
#endif
#if __has_include("sequences_sums/problems.hpp")
        {"sequences_sums", sequences_sums::problems()},
#endif
#if __has_include("counting/problems.hpp")
        {"counting", counting::problems()},
#endif
#if __has_include("logic_proof/problems.hpp")
        {"logic_proof", logic_proof::problems()},
#endif
#if __has_include("sets_orders/problems.hpp")
        {"sets_orders", sets_orders::problems()},
#endif
#if __has_include("graphs/problems.hpp")
        {"graphs", graphs::problems()},
#endif
#if __has_include("complexity/problems.hpp")
        {"complexity", complexity::problems()},
#endif
#if __has_include("number_theory/problems.hpp")
        {"number_theory", number_theory::problems()},
#endif
#if __has_include("vectors/problems.hpp")
        {"vectors", vectors::problems()},
#endif
#if __has_include("matrices/problems.hpp")
        {"matrices", matrices::problems()},
#endif
#if __has_include("eigen_svd/problems.hpp")
        {"eigen_svd", eigen_svd::problems()},
#endif
#if __has_include("coding/problems.hpp")
        {"coding", coding::problems()},
#endif
#if __has_include("derivatives/problems.hpp")
        {"derivatives", derivatives::problems()},
#endif
#if __has_include("integrals/problems.hpp")
        {"integrals", integrals::problems()},
#endif
#if __has_include("backprop/problems.hpp")
        {"backprop", backprop::problems()},
#endif
#if __has_include("optimization/problems.hpp")
        {"optimization", optimization::problems()},
#endif
#if __has_include("probability/problems.hpp")
        {"probability", probability::problems()},
#endif
#if __has_include("expectation/problems.hpp")
        {"expectation", expectation::problems()},
#endif
#if __has_include("distributions/problems.hpp")
        {"distributions", distributions::problems()},
#endif
#if __has_include("averages_tails/problems.hpp")
        {"averages_tails", averages_tails::problems()},
#endif
#if __has_include("randomness/problems.hpp")
        {"randomness", randomness::problems()},
#endif
#if __has_include("stochastic/problems.hpp")
        {"stochastic", stochastic::problems()},
#endif
#if __has_include("queueing/problems.hpp")
        {"queueing", queueing::problems()},
#endif
#if __has_include("reliability/problems.hpp")
        {"reliability", reliability::problems()},
#endif
#if __has_include("statistics/problems.hpp")
        {"statistics", statistics::problems()},
#endif
#if __has_include("inference/problems.hpp")
        {"inference", inference::problems()},
#endif
#if __has_include("metrics/problems.hpp")
        {"metrics", metrics::problems()},
#endif
#if __has_include("information/problems.hpp")
        {"information", information::problems()},
#endif
#if __has_include("numerics/problems.hpp")
        {"numerics", numerics::problems()},
#endif
#if __has_include("sketches/problems.hpp")
        {"sketches", sketches::problems()},
#endif
#if __has_include("geometry/problems.hpp")
        {"geometry", geometry::problems()},
#endif
#if __has_include("signals/problems.hpp")
        {"signals", signals::problems()},
#endif
#if __has_include("decisions/problems.hpp")
        {"decisions", decisions::problems()},
#endif
    };
}

}  // namespace review
