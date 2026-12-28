#pragma once
/// @file
/// Two trees that both repos use: a tree of hashes (Merkle tree) and a prefix tree (trie).

#include <algorithm>
#include <functional>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

#include "common/hash.hpp"

namespace graphs {

/// A Merkle tree over 1, 2, 4, 8, ... values. Every leaf is the hash of a value, and every other node is the
/// hash of its two children. Level 0 is the root.
class HashTree {
  public:
    explicit HashTree(const std::vector<std::string>& values) {
        if (values.empty() || (values.size() & (values.size() - 1)) != 0)
            throw std::invalid_argument("a HashTree needs 1, 2, 4, 8, ... values");
        std::vector<std::string> level;
        for (const std::string& v : values) level.push_back(leaf(v));
        levels_.push_back(level);
        while (level.size() > 1) {
            std::vector<std::string> above;
            for (std::size_t i = 0; i < level.size(); i += 2) above.push_back(parent(level[i], level[i + 1]));
            level = above;
            levels_.insert(levels_.begin(), level);
        }
    }

    /// The first byte is 0 for a leaf and 1 for a parent, as in RFC 9162. So nobody can pass off a parent as a value.
    static std::string leaf(const std::string& value) { return lab::sha256(std::string(1, '\0') + value); }
    static std::string parent(const std::string& left, const std::string& right) {
        return lab::sha256(std::string(1, '\1') + left + right);
    }

    int depth() const { return static_cast<int>(levels_.size()) - 1; }
    const std::string& at(int level, int i) const { return levels_[level][i]; }
    const std::string& root() const { return levels_[0][0]; }

    /// The hashes that prove that value number i is in the tree: on every level the sibling, that is the
    /// other child of the same parent. From the bottom to the top.
    std::vector<std::string> proof(int i) const {
        std::vector<std::string> siblings;
        for (int level = depth(); level > 0; --level, i /= 2) siblings.push_back(at(level, i ^ 1));
        return siblings;
    }

  private:
    std::vector<std::vector<std::string>> levels_;
};

/// The root that follows from one value and its proof. Compare it with the published root.
inline std::string root_from(const std::string& value, int i, const std::vector<std::string>& siblings) {
    std::string h = HashTree::leaf(value);
    for (const std::string& s : siblings) {
        h = i % 2 ? HashTree::parent(s, h) : HashTree::parent(h, s);
        i /= 2;
    }
    return h;
}

/// Where do two copies differ? One side sends the hash of the root. Wherever the hashes differ, it sends the
/// hashes of the two children next.
struct Comparison {
    std::vector<int> leaves;             ///< the values that differ
    int hashes = 0;                      ///< how many hashes were sent
    std::vector<std::vector<int>> sent;  ///< which nodes were sent on each level
};
inline Comparison compare(const HashTree& a, const HashTree& b) {
    Comparison c;
    std::vector<int> ask = {0};
    for (int level = 0; level <= a.depth(); ++level) {
        c.sent.push_back(ask);
        c.hashes += static_cast<int>(ask.size());
        std::vector<int> below;
        for (const int i : ask) {
            if (a.at(level, i) == b.at(level, i)) continue;  // equal hashes: everything below is equal
            if (level == a.depth())
                c.leaves.push_back(i);
            else {
                below.push_back(2 * i);
                below.push_back(2 * i + 1);
            }
        }
        ask = below;
    }
    return c;
}

/// How many hashes prove that entry i is in a log of n entries, for any n (the tree of RFC 9162: the left
/// part gets the largest power of two that is smaller than n).
inline int proof_length(long long i, long long n) {
    if (n <= 1) return 0;
    long long left = 1;
    while (2 * left < n) left *= 2;
    return 1 + (i < left ? proof_length(i, left) : proof_length(i - left, n - left));
}

/// A prefix tree: every node is the beginning of at least one word.
class PrefixTree {
  public:
    struct Node {
        std::string text;  ///< the letters on the way from the root
        std::map<char, int> children;
        bool is_word = false;
    };
    explicit PrefixTree(const std::vector<std::string>& words) : nodes_(1) {
        for (const std::string& w : words) {
            int v = 0;
            for (const char c : w) {
                const auto it = nodes_[v].children.find(c);
                if (it != nodes_[v].children.end()) {
                    v = it->second;
                    continue;
                }
                const int fresh = static_cast<int>(nodes_.size());
                const std::string text = nodes_[v].text + c;
                nodes_[v].children[c] = fresh;
                nodes_.push_back({text, {}, false});
                v = fresh;
            }
            nodes_[v].is_word = true;
        }
    }

    const std::vector<Node>& nodes() const { return nodes_; }
    /// The node of this beginning, or -1. `steps` counts the nodes below the root that were visited.
    int find(const std::string& beginning, int* steps = nullptr) const {
        int v = 0;
        for (const char c : beginning) {
            const auto it = nodes_[v].children.find(c);
            if (it == nodes_[v].children.end()) return -1;
            v = it->second;
            if (steps) ++*steps;
        }
        return v;
    }
    /// All words that begin like this, in alphabetical order.
    std::vector<std::string> words(const std::string& beginning) const {
        std::vector<std::string> out;
        const std::function<void(int)> walk = [&](int v) {
            if (nodes_[v].is_word) out.push_back(nodes_[v].text);
            for (const auto& [c, child] : nodes_[v].children) walk(child);
        };
        if (const int v = find(beginning); v >= 0) walk(v);
        return out;
    }
    /// The nodes that are left when a chain without a fork becomes a single edge: the root, the ends of words
    /// and the forks.
    int compressed_size() const {
        int n = 0;
        for (std::size_t v = 0; v < nodes_.size(); ++v)
            n += v == 0 || nodes_[v].is_word || nodes_[v].children.size() > 1;
        return n;
    }

  private:
    std::vector<Node> nodes_;
};

}  // namespace graphs
