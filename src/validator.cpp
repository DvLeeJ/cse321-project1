#include "validator.h"

#include <stdexcept>

void require_valid_tree(const IndexTree& tree) {
    if (!tree.validate_structure()) {
        throw std::runtime_error("Tree validation failed for: " + tree.name());
    }
}
