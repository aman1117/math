#pragma once
/// @file
/// The modules in study order. The run script, the docs check and the practice program use this list.

#include <string>
#include <vector>

inline const std::vector<std::string> MODULES = {
    // Language and numbers
    "notation", "units", "functions", "exponents_logs", "sequences_sums", "counting",
    // Discrete structures
    "logic_proof", "sets_orders", "graphs", "complexity", "number_theory",
    // Linear algebra
    "vectors", "matrices", "eigen_svd", "coding",
    // Change
    "derivatives", "integrals", "backprop", "optimization",
    // Chance
    "probability", "expectation", "distributions", "averages_tails", "randomness", "stochastic", "queueing",
    "reliability",
    // Data
    "statistics", "inference", "metrics", "information",
    // Computers, space and decisions
    "numerics", "sketches", "geometry", "signals", "decisions"};

/// The core route: the lessons that the other two repositories use most, in the order of the book. README.md shows the
/// same list, the modules mark them with a star, and ./run review/today --core practises them.
inline const std::vector<std::string> CORE_LESSONS = {
    "notation#sums-and-products",
    "notation#max-min-and-argmax",
    "notation#percent-and-percentage-points",
    "notation#powers-of-ten-and-powers-of-two",
    "units#units-and-conversions",
    "units#rates-amount-time-and-rate",
    "units#ratios-and-amplification",
    "units#peaks-averages-and-headroom",
    "units#cost-models",
    "units#rounding-significant-digits-and-error",
    "functions#what-a-function-is",
    "functions#straight-lines",
    "functions#inverse-proportion",
    "functions#quadratic-and-power-law-growth",
    "functions#floor-ceiling-and-rounding",
    "functions#minimum-maximum-and-clamping",
    "functions#weighted-averages-and-interpolation",
    "exponents_logs#exponents",
    "exponents_logs#logarithms",
    "sequences_sums#monotone-sequences-and-limits",
    "counting#multiply-choices-add-cases",
    "counting#the-pigeonhole-principle",
    "logic_proof#bounds",
    "sets_orders#sets-and-their-operations",
    "sets_orders#total-orders",
    "sets_orders#commutative-associative-idempotent",
    "number_theory#remainders-and-modular-arithmetic",
    "probability#not-or-and",
    "probability#independence-and-when-it-fails",
    "expectation#expected-value",
    "distributions#uniform",
    "averages_tails#the-standard-error",
    "queueing#load-service-time-and-utilisation",
    "queueing#littles-law",
    "statistics#mean-and-median",
    "statistics#percentiles",
};
