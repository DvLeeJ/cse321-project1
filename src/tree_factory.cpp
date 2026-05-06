#include "tree_common.h"

#include <memory>
#include <stdexcept>

#include "btree.h"
#include "bplustree.h"
#include "bstartree.h"

std::unique_ptr<IndexTree> make_tree(const std::string& tree_type, int order) {
    if (order < 3) {
        throw std::invalid_argument("Tree order must be at least 3.");
    }

    if (tree_type == "btree") {
        return std::make_unique<BTree>(order);
    }
    if (tree_type == "bplustree") {
        return std::make_unique<BPlusTree>(order);
    }
    if (tree_type == "bstartree") {
        return std::make_unique<BStarTree>(order);
    }

    throw std::invalid_argument("Unknown tree type: " + tree_type);
}
