#include "bplustree.h"

#include <algorithm>
#include <limits>
#include <stdexcept>

BPlusTree::BPlusTree(int order) : root_(std::make_unique<Node>(true)), order_(order) {
    if (order_ < 3) {
        throw std::invalid_argument("B+-tree order must be at least 3.");
    }
    metrics_.tree_name = name();
    metrics_.order = order_;
    metrics_.node_count = 1;
    metrics_.height = 1;
}

std::string BPlusTree::name() const { return "bplustree"; }
int BPlusTree::order() const { return order_; }

int BPlusTree::min_child_count() const {
    return order_;
}

int BPlusTree::min_internal_key_count(bool is_root) const {
    return is_root ? 0 : (min_child_count() - 1);
}

int BPlusTree::min_leaf_key_count(bool is_root) const {
    return is_root ? 0 : (min_child_count() - 1);
}

bool BPlusTree::is_full(const Node& node) const {
    return static_cast<int>(node.keys.size()) >= (2 * order_ - 1);
}

const BPlusTree::Node* BPlusTree::find_leaf(Key key) const {
    const Node* current = root_.get();
    while (!current->leaf) {
        const auto it = std::upper_bound(current->keys.begin(), current->keys.end(), key);
        const std::size_t child_index = static_cast<std::size_t>(std::distance(current->keys.begin(), it));
        current = current->children[child_index].get();
    }
    return current;
}

BPlusTree::Node* BPlusTree::find_leaf(Key key) {
    return const_cast<Node*>(static_cast<const BPlusTree*>(this)->find_leaf(key));
}

SearchResult BPlusTree::search_leaf(const Node* leaf, Key key) const {
    const auto it = std::lower_bound(leaf->keys.begin(), leaf->keys.end(), key);
    if (it == leaf->keys.end() || *it != key) {
        return SearchResult{};
    }
    const std::size_t index = static_cast<std::size_t>(std::distance(leaf->keys.begin(), it));
    return SearchResult{true, leaf->rids[index]};
}

void BPlusTree::split_child(Node* parent, std::size_t child_index) {
    Node* child = parent->children[child_index].get();
    auto sibling = std::make_unique<Node>(child->leaf);

    if (child->leaf) {
        const std::size_t split_index = static_cast<std::size_t>(order_);

        sibling->keys.assign(child->keys.begin() + static_cast<std::ptrdiff_t>(split_index), child->keys.end());
        sibling->rids.assign(child->rids.begin() + static_cast<std::ptrdiff_t>(split_index), child->rids.end());

        child->keys.resize(split_index);
        child->rids.resize(split_index);

        sibling->next = child->next;
        child->next = sibling.get();

        parent->keys.insert(parent->keys.begin() + static_cast<std::ptrdiff_t>(child_index), sibling->keys.front());
        parent->children.insert(parent->children.begin() + static_cast<std::ptrdiff_t>(child_index + 1), std::move(sibling));
    } else {
        const std::size_t middle = static_cast<std::size_t>(order_ - 1);
        const Key promoted_key = child->keys[middle];

        sibling->keys.assign(child->keys.begin() + static_cast<std::ptrdiff_t>(middle + 1), child->keys.end());
        child->keys.resize(middle);

        sibling->children.assign(
            std::make_move_iterator(child->children.begin() + static_cast<std::ptrdiff_t>(middle + 1)),
            std::make_move_iterator(child->children.end()));
        child->children.resize(middle + 1);

        parent->keys.insert(parent->keys.begin() + static_cast<std::ptrdiff_t>(child_index), promoted_key);
        parent->children.insert(parent->children.begin() + static_cast<std::ptrdiff_t>(child_index + 1), std::move(sibling));
    }

    ++metrics_.split_count;
}

void BPlusTree::insert_non_full(Node* node, Key key, RID rid) {
    if (node->leaf) {
        const auto it = std::lower_bound(node->keys.begin(), node->keys.end(), key);
        const std::size_t index = static_cast<std::size_t>(std::distance(node->keys.begin(), it));
        if (it != node->keys.end() && *it == key) {
            node->rids[index] = rid;
            return;
        }

        node->keys.insert(it, key);
        node->rids.insert(node->rids.begin() + static_cast<std::ptrdiff_t>(index), rid);
        return;
    }

    const auto it = std::upper_bound(node->keys.begin(), node->keys.end(), key);
    std::size_t child_index = static_cast<std::size_t>(std::distance(node->keys.begin(), it));

    if (is_full(*node->children[child_index])) {
        split_child(node, child_index);
        if (key >= node->keys[child_index]) {
            ++child_index;
        }
    }

    insert_non_full(node->children[child_index].get(), key, rid);
    refresh_separator_after_child_change(node, child_index);
}

void BPlusTree::insert(Key key, RID rid) {
    if (search(key).found) {
        insert_non_full(root_.get(), key, rid);
        return;
    }

    if (is_full(*root_)) {
        auto new_root = std::make_unique<Node>(false);
        new_root->children.push_back(std::move(root_));
        split_child(new_root.get(), 0);
        root_ = std::move(new_root);
    }

    insert_non_full(root_.get(), key, rid);
}

SearchResult BPlusTree::search(Key key) const {
    return search_leaf(find_leaf(key), key);
}

Key BPlusTree::leftmost_key(const Node* node) const {
    const Node* current = node;
    while (!current->leaf) {
        current = current->children.front().get();
    }
    return current->keys.front();
}

void BPlusTree::refresh_separator_after_child_change(Node* parent, std::size_t child_index) {
    if (child_index > 0 && child_index - 1 < parent->keys.size() && !parent->children[child_index]->keys.empty()) {
        parent->keys[child_index - 1] = leftmost_key(parent->children[child_index].get());
    }
}

void BPlusTree::borrow_leaf_from_left(Node* parent, std::size_t child_index) {
    Node* child = parent->children[child_index].get();
    Node* left = parent->children[child_index - 1].get();

    child->keys.insert(child->keys.begin(), left->keys.back());
    child->rids.insert(child->rids.begin(), left->rids.back());
    left->keys.pop_back();
    left->rids.pop_back();

    parent->keys[child_index - 1] = child->keys.front();
}

void BPlusTree::borrow_leaf_from_right(Node* parent, std::size_t child_index) {
    Node* child = parent->children[child_index].get();
    Node* right = parent->children[child_index + 1].get();

    child->keys.push_back(right->keys.front());
    child->rids.push_back(right->rids.front());
    right->keys.erase(right->keys.begin());
    right->rids.erase(right->rids.begin());

    parent->keys[child_index] = right->keys.front();
}

void BPlusTree::borrow_internal_from_left(Node* parent, std::size_t child_index) {
    Node* child = parent->children[child_index].get();
    Node* left = parent->children[child_index - 1].get();

    child->keys.insert(child->keys.begin(), parent->keys[child_index - 1]);
    child->children.insert(child->children.begin(), std::move(left->children.back()));
    left->children.pop_back();

    parent->keys[child_index - 1] = left->keys.back();
    left->keys.pop_back();
}

void BPlusTree::borrow_internal_from_right(Node* parent, std::size_t child_index) {
    Node* child = parent->children[child_index].get();
    Node* right = parent->children[child_index + 1].get();

    child->keys.push_back(parent->keys[child_index]);
    child->children.push_back(std::move(right->children.front()));
    right->children.erase(right->children.begin());

    parent->keys[child_index] = right->keys.front();
    right->keys.erase(right->keys.begin());
}

void BPlusTree::merge_leaf_children(Node* parent, std::size_t left_child_index) {
    Node* left = parent->children[left_child_index].get();
    std::unique_ptr<Node> right = std::move(parent->children[left_child_index + 1]);

    left->keys.insert(left->keys.end(), right->keys.begin(), right->keys.end());
    left->rids.insert(left->rids.end(), right->rids.begin(), right->rids.end());
    left->next = right->next;

    parent->keys.erase(parent->keys.begin() + static_cast<std::ptrdiff_t>(left_child_index));
    parent->children.erase(parent->children.begin() + static_cast<std::ptrdiff_t>(left_child_index + 1));

    ++metrics_.merge_count;
}

void BPlusTree::merge_internal_children(Node* parent, std::size_t left_child_index) {
    Node* left = parent->children[left_child_index].get();
    std::unique_ptr<Node> right = std::move(parent->children[left_child_index + 1]);

    left->keys.push_back(parent->keys[left_child_index]);
    left->keys.insert(left->keys.end(), right->keys.begin(), right->keys.end());
    left->children.insert(left->children.end(),
                          std::make_move_iterator(right->children.begin()),
                          std::make_move_iterator(right->children.end()));

    parent->keys.erase(parent->keys.begin() + static_cast<std::ptrdiff_t>(left_child_index));
    parent->children.erase(parent->children.begin() + static_cast<std::ptrdiff_t>(left_child_index + 1));

    ++metrics_.merge_count;
}

std::size_t BPlusTree::ensure_child_has_capacity_for_delete(Node* parent, std::size_t child_index) {
    Node* child = parent->children[child_index].get();
    const int minimum = child->leaf ? min_leaf_key_count(false) : min_internal_key_count(false);
    if (static_cast<int>(child->keys.size()) > minimum) {
        return child_index;
    }

    if (child_index > 0) {
        Node* left = parent->children[child_index - 1].get();
        const int left_min = left->leaf ? min_leaf_key_count(false) : min_internal_key_count(false);
        if (static_cast<int>(left->keys.size()) > left_min) {
            if (child->leaf) {
                borrow_leaf_from_left(parent, child_index);
            } else {
                borrow_internal_from_left(parent, child_index);
            }
            return child_index;
        }
    }

    if (child_index + 1 < parent->children.size()) {
        Node* right = parent->children[child_index + 1].get();
        const int right_min = right->leaf ? min_leaf_key_count(false) : min_internal_key_count(false);
        if (static_cast<int>(right->keys.size()) > right_min) {
            if (child->leaf) {
                borrow_leaf_from_right(parent, child_index);
            } else {
                borrow_internal_from_right(parent, child_index);
            }
            return child_index;
        }
    }

    if (child_index + 1 < parent->children.size()) {
        if (child->leaf) {
            merge_leaf_children(parent, child_index);
        } else {
            merge_internal_children(parent, child_index);
        }
        return child_index;
    }

    if (child->leaf) {
        merge_leaf_children(parent, child_index - 1);
    } else {
        merge_internal_children(parent, child_index - 1);
    }
    return child_index - 1;
}

void BPlusTree::remove_from_node(Node* node, Key key) {
    if (node->leaf) {
        const auto it = std::lower_bound(node->keys.begin(), node->keys.end(), key);
        if (it == node->keys.end() || *it != key) {
            return;
        }
        const std::size_t index = static_cast<std::size_t>(std::distance(node->keys.begin(), it));
        node->keys.erase(it);
        node->rids.erase(node->rids.begin() + static_cast<std::ptrdiff_t>(index));
        return;
    }

    const auto it = std::upper_bound(node->keys.begin(), node->keys.end(), key);
    std::size_t child_index = static_cast<std::size_t>(std::distance(node->keys.begin(), it));
    child_index = ensure_child_has_capacity_for_delete(node, child_index);

    remove_from_node(node->children[child_index].get(), key);

    if (child_index < node->children.size()) {
        refresh_separator_after_child_change(node, child_index);
    }
    if (child_index + 1 < node->children.size()) {
        refresh_separator_after_child_change(node, child_index + 1);
    }
}

void BPlusTree::remove(Key key) {
    if (!root_) {
        return;
    }

    remove_from_node(root_.get(), key);

    if (!root_->leaf && root_->keys.empty()) {
        root_ = std::move(root_->children.front());
    }

    if (!root_) {
        root_ = std::make_unique<Node>(true);
    }
}

RangeResult BPlusTree::range_query(Key start_key, Key end_key) const {
    RangeResult result;
    if (start_key > end_key) {
        return result;
    }

    const Node* leaf = find_leaf(start_key);
    while (leaf != nullptr) {
        for (std::size_t i = 0; i < leaf->keys.size(); ++i) {
            if (leaf->keys[i] < start_key) {
                continue;
            }
            if (leaf->keys[i] > end_key) {
                return result;
            }
            result.rids.push_back(leaf->rids[i]);
        }
        leaf = leaf->next;
    }

    return result;
}

bool BPlusTree::validate_node(const Node* node,
                              bool is_root,
                              int depth,
                              int* expected_leaf_depth,
                              const Node** previous_leaf,
                              std::size_t* node_count,
                              std::size_t* key_count) const {
    ++(*node_count);
    *key_count += node->keys.size();

    if (!std::is_sorted(node->keys.begin(), node->keys.end())) {
        return false;
    }

    if (node->leaf) {
        if (node->keys.size() != node->rids.size()) {
            return false;
        }
        if (!is_root && static_cast<int>(node->keys.size()) < min_leaf_key_count(false)) {
            return false;
        }
        if (static_cast<int>(node->keys.size()) > (2 * order_ - 1)) {
            return false;
        }
        if (*expected_leaf_depth == -1) {
            *expected_leaf_depth = depth;
        }
        if (*expected_leaf_depth != depth) {
            return false;
        }
        if (*previous_leaf != nullptr) {
            if ((*previous_leaf)->next != node) {
                return false;
            }
            if (!(*previous_leaf)->keys.empty() && !node->keys.empty() &&
                (*previous_leaf)->keys.back() >= node->keys.front()) {
                return false;
            }
        }
        *previous_leaf = node;
        return true;
    }

    if (node->children.size() != node->keys.size() + 1) {
        return false;
    }
    if (!is_root && static_cast<int>(node->keys.size()) < min_internal_key_count(false)) {
        return false;
    }
    if (static_cast<int>(node->keys.size()) > (2 * order_ - 1)) {
        return false;
    }

    for (std::size_t i = 1; i < node->children.size(); ++i) {
        if (node->keys[i - 1] != leftmost_key(node->children[i].get())) {
            return false;
        }
    }

    for (const auto& child : node->children) {
        if (!validate_node(child.get(), false, depth + 1, expected_leaf_depth, previous_leaf, node_count, key_count)) {
            return false;
        }
    }
    return true;
}

int BPlusTree::compute_height(const Node* node) const {
    int height = 1;
    const Node* current = node;
    while (!current->leaf) {
        ++height;
        current = current->children.front().get();
    }
    return height;
}

double BPlusTree::compute_utilization(std::size_t key_count, std::size_t node_count) const {
    if (node_count == 0) {
        return 0.0;
    }
    const double capacity = static_cast<double>(node_count) * static_cast<double>(2 * order_ - 1);
    return capacity == 0.0 ? 0.0 : static_cast<double>(key_count) / capacity;
}

TreeMetrics BPlusTree::collect_metrics() const {
    TreeMetrics snapshot = metrics_;
    std::size_t node_count = 0;
    std::size_t key_count = 0;
    int expected_leaf_depth = -1;
    const Node* previous_leaf = nullptr;
    const bool valid =
        validate_node(root_.get(), true, 0, &expected_leaf_depth, &previous_leaf, &node_count, &key_count);

    snapshot.node_count = node_count;
    snapshot.height = compute_height(root_.get());
    snapshot.node_utilization = valid ? compute_utilization(key_count, node_count) : 0.0;
    return snapshot;
}

void BPlusTree::reset_metrics() {
    metrics_ = TreeMetrics{};
    metrics_.tree_name = name();
    metrics_.order = order_;
    metrics_.node_count = 1;
    metrics_.height = 1;
}

bool BPlusTree::validate_structure() const {
    int expected_leaf_depth = -1;
    const Node* previous_leaf = nullptr;
    std::size_t node_count = 0;
    std::size_t key_count = 0;
    return validate_node(root_.get(), true, 0, &expected_leaf_depth, &previous_leaf, &node_count, &key_count);
}
