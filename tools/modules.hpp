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
    "probability", "expectation", "distributions", "averages_tails", "randomness", "stochastic", "queueing", "reliability",
    // Data
    "statistics", "inference", "metrics", "information",
    // Computers, space and decisions
    "numerics", "sketches", "geometry", "signals", "decisions"};
