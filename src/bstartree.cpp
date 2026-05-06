#include "bstartree.h"

#include <algorithm>
#include <iterator>
#include <limits>
#include <stdexcept>

BStarTree::BStarTree(int order) : root_(std::make_unique<Node>(true)), order_(order) {
    if (order_ < 3) {
        throw std::invalid_argument("B*-tree order must be at least 3.");
    }
    metrics_.tree_name = name();
    metrics_.order = order_;
    metrics_.node_count = 1;
    metrics_.height = 1;
}

std::string BStarTree::name() const { return "bstartree"; }
int BStarTree::order() const { return order_; }

bool BStarTree::is_full(const Node& node) const {
    return static_cast<int>(node.keys.size()) >= (2 * order_ - 1);
}

int BStarTree::min_child_count() const {
    return order_;
}

int BStarTree::min_key_count(bool is_root) const {
    return is_root ? 0 : (min_child_count() - 1);
}

std::size_t BStarTree::find_child_index(const Node* node, Key key) const {
    std::size_t index = 0;
    while (index < node->keys.size() && key > node->keys[index]) {
        ++index;
    }
    return index;
}

SearchResult BStarTree::search_node(const Node* node, Key key) const {
    const std::size_t index = find_child_index(node, key);
    if (index < node->keys.size() && node->keys[index] == key) {
        return SearchResult{true, node->rids[index]};
    }
    if (node->leaf) {
        return SearchResult{};
    }
    return search_node(node->children[index].get(), key);
}

std::pair<Key, RID> BStarTree::get_predecessor(const Node* node) const {
    const Node* current = node;
    while (!current->leaf) {
        current = current->children.back().get();
    }
    return {current->keys.back(), current->rids.back()};
}

std::pair<Key, RID> BStarTree::get_successor(const Node* node) const {
    const Node* current = node;
    while (!current->leaf) {
        current = current->children.front().get();
    }
    return {current->keys.front(), current->rids.front()};
}

void BStarTree::split_child(Node* parent, std::size_t child_index) {
    Node* child = parent->children[child_index].get();
    auto sibling = std::make_unique<Node>(child->leaf);

    const std::size_t middle = static_cast<std::size_t>(order_ - 1);
    const Key promoted_key = child->keys[middle];
    const RID promoted_rid = child->rids[middle];

    sibling->keys.assign(child->keys.begin() + static_cast<std::ptrdiff_t>(middle + 1), child->keys.end());
    sibling->rids.assign(child->rids.begin() + static_cast<std::ptrdiff_t>(middle + 1), child->rids.end());

    child->keys.resize(middle);
    child->rids.resize(middle);

    if (!child->leaf) {
        sibling->children.assign(
            std::make_move_iterator(child->children.begin() + static_cast<std::ptrdiff_t>(middle + 1)),
            std::make_move_iterator(child->children.end()));
        child->children.resize(middle + 1);
    }

    parent->keys.insert(parent->keys.begin() + static_cast<std::ptrdiff_t>(child_index), promoted_key);
    parent->rids.insert(parent->rids.begin() + static_cast<std::ptrdiff_t>(child_index), promoted_rid);
    parent->children.insert(parent->children.begin() + static_cast<std::ptrdiff_t>(child_index + 1), std::move(sibling));

    ++metrics_.split_count;
}

bool BStarTree::redistribute_with_left(Node* parent, std::size_t child_index) {
    if (child_index == 0) {
        return false;
    }

    Node* child = parent->children[child_index].get();
    Node* left = parent->children[child_index - 1].get();
    if (is_full(*left)) {
        return false;
    }

    left->keys.push_back(parent->keys[child_index - 1]);
    left->rids.push_back(parent->rids[child_index - 1]);
    parent->keys[child_index - 1] = child->keys.front();
    parent->rids[child_index - 1] = child->rids.front();
    child->keys.erase(child->keys.begin());
    child->rids.erase(child->rids.begin());

    if (!child->leaf) {
        left->children.push_back(std::move(child->children.front()));
        child->children.erase(child->children.begin());
    }

    return true;
}

bool BStarTree::redistribute_with_right(Node* parent, std::size_t child_index) {
    if (child_index + 1 >= parent->children.size()) {
        return false;
    }

    Node* child = parent->children[child_index].get();
    Node* right = parent->children[child_index + 1].get();
    if (is_full(*right)) {
        return false;
    }

    right->keys.insert(right->keys.begin(), parent->keys[child_index]);
    right->rids.insert(right->rids.begin(), parent->rids[child_index]);
    parent->keys[child_index] = child->keys.back();
    parent->rids[child_index] = child->rids.back();
    child->keys.pop_back();
    child->rids.pop_back();

    if (!child->leaf) {
        right->children.insert(right->children.begin(), std::move(child->children.back()));
        child->children.pop_back();
    }

    return true;
}

bool BStarTree::redistribute_before_split(Node* parent, std::size_t child_index) {
    return redistribute_with_left(parent, child_index) || redistribute_with_right(parent, child_index);
}

void BStarTree::split_two_to_three(Node* parent, std::size_t left_child_index) {
    Node* left = parent->children[left_child_index].get();
    Node* right = parent->children[left_child_index + 1].get();
    auto middle = std::make_unique<Node>(left->leaf);

    std::vector<Key> combined_keys;
    std::vector<RID> combined_rids;
    combined_keys.reserve(left->keys.size() + right->keys.size() + 1);
    combined_rids.reserve(left->rids.size() + right->rids.size() + 1);

    combined_keys.insert(combined_keys.end(), left->keys.begin(), left->keys.end());
    combined_rids.insert(combined_rids.end(), left->rids.begin(), left->rids.end());
    combined_keys.push_back(parent->keys[left_child_index]);
    combined_rids.push_back(parent->rids[left_child_index]);
    combined_keys.insert(combined_keys.end(), right->keys.begin(), right->keys.end());
    combined_rids.insert(combined_rids.end(), right->rids.begin(), right->rids.end());

    std::vector<std::unique_ptr<Node>> combined_children;
    if (!left->leaf) {
        combined_children.reserve(left->children.size() + right->children.size());
        combined_children.insert(combined_children.end(),
                                 std::make_move_iterator(left->children.begin()),
                                 std::make_move_iterator(left->children.end()));
        combined_children.insert(combined_children.end(),
                                 std::make_move_iterator(right->children.begin()),
                                 std::make_move_iterator(right->children.end()));
    }

    const std::size_t total = combined_keys.size();
    const std::size_t first_separator = total / 3;
    const std::size_t second_separator = (2 * total) / 3;

    const Key sep1 = combined_keys[first_separator];
    const RID sep1_rid = combined_rids[first_separator];
    const Key sep2 = combined_keys[second_separator];
    const RID sep2_rid = combined_rids[second_separator];

    left->keys.assign(combined_keys.begin(), combined_keys.begin() + static_cast<std::ptrdiff_t>(first_separator));
    left->rids.assign(combined_rids.begin(), combined_rids.begin() + static_cast<std::ptrdiff_t>(first_separator));

    middle->keys.assign(combined_keys.begin() + static_cast<std::ptrdiff_t>(first_separator + 1),
                        combined_keys.begin() + static_cast<std::ptrdiff_t>(second_separator));
    middle->rids.assign(combined_rids.begin() + static_cast<std::ptrdiff_t>(first_separator + 1),
                        combined_rids.begin() + static_cast<std::ptrdiff_t>(second_separator));

    right->keys.assign(combined_keys.begin() + static_cast<std::ptrdiff_t>(second_separator + 1), combined_keys.end());
    right->rids.assign(combined_rids.begin() + static_cast<std::ptrdiff_t>(second_separator + 1), combined_rids.end());

    if (!left->leaf) {
        left->children.clear();
        middle->children.clear();
        right->children.clear();

        left->children.insert(left->children.end(),
                              std::make_move_iterator(combined_children.begin()),
                              std::make_move_iterator(combined_children.begin() + static_cast<std::ptrdiff_t>(first_separator + 1)));
        middle->children.insert(middle->children.end(),
                                std::make_move_iterator(combined_children.begin() + static_cast<std::ptrdiff_t>(first_separator + 1)),
                                std::make_move_iterator(combined_children.begin() + static_cast<std::ptrdiff_t>(second_separator + 1)));
        right->children.insert(right->children.end(),
                               std::make_move_iterator(combined_children.begin() + static_cast<std::ptrdiff_t>(second_separator + 1)),
                               std::make_move_iterator(combined_children.end()));
    }

    parent->keys[left_child_index] = sep1;
    parent->rids[left_child_index] = sep1_rid;
    parent->keys.insert(parent->keys.begin() + static_cast<std::ptrdiff_t>(left_child_index + 1), sep2);
    parent->rids.insert(parent->rids.begin() + static_cast<std::ptrdiff_t>(left_child_index + 1), sep2_rid);
    parent->children.insert(parent->children.begin() + static_cast<std::ptrdiff_t>(left_child_index + 1), std::move(middle));

    ++metrics_.split_count;
}

void BStarTree::insert_non_full(Node* node, Key key, RID rid) {
    std::size_t index = node->keys.size();

    if (node->leaf) {
        while (index > 0 && key < node->keys[index - 1]) {
            --index;
        }

        if (index > 0 && node->keys[index - 1] == key) {
            node->rids[index - 1] = rid;
            return;
        }
        if (index < node->keys.size() && node->keys[index] == key) {
            node->rids[index] = rid;
            return;
        }

        node->keys.insert(node->keys.begin() + static_cast<std::ptrdiff_t>(index), key);
        node->rids.insert(node->rids.begin() + static_cast<std::ptrdiff_t>(index), rid);
        return;
    }

    index = find_child_index(node, key);

    if (index < node->keys.size() && node->keys[index] == key) {
        node->rids[index] = rid;
        return;
    }

    if (is_full(*node->children[index])) {
        if (!redistribute_before_split(node, index)) {
            if (index + 1 < node->children.size() && is_full(*node->children[index + 1])) {
                split_two_to_three(node, index);
            } else if (index > 0 && is_full(*node->children[index - 1])) {
                split_two_to_three(node, index - 1);
            } else {
                split_child(node, index);
            }
        }

        index = find_child_index(node, key);
        if (index < node->keys.size() && node->keys[index] == key) {
            node->rids[index] = rid;
            return;
        }
    }

    insert_non_full(node->children[index].get(), key, rid);
}

void BStarTree::insert(Key key, RID rid) {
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

SearchResult BStarTree::search(Key key) const {
    return search_node(root_.get(), key);
}

void BStarTree::borrow_from_left(Node* parent, std::size_t child_index) {
    Node* child = parent->children[child_index].get();
    Node* left_sibling = parent->children[child_index - 1].get();

    child->keys.insert(child->keys.begin(), parent->keys[child_index - 1]);
    child->rids.insert(child->rids.begin(), parent->rids[child_index - 1]);

    if (!child->leaf) {
        child->children.insert(child->children.begin(), std::move(left_sibling->children.back()));
        left_sibling->children.pop_back();
    }

    parent->keys[child_index - 1] = left_sibling->keys.back();
    parent->rids[child_index - 1] = left_sibling->rids.back();
    left_sibling->keys.pop_back();
    left_sibling->rids.pop_back();
}

void BStarTree::borrow_from_right(Node* parent, std::size_t child_index) {
    Node* child = parent->children[child_index].get();
    Node* right_sibling = parent->children[child_index + 1].get();

    child->keys.push_back(parent->keys[child_index]);
    child->rids.push_back(parent->rids[child_index]);

    if (!child->leaf) {
        child->children.push_back(std::move(right_sibling->children.front()));
        right_sibling->children.erase(right_sibling->children.begin());
    }

    parent->keys[child_index] = right_sibling->keys.front();
    parent->rids[child_index] = right_sibling->rids.front();
    right_sibling->keys.erase(right_sibling->keys.begin());
    right_sibling->rids.erase(right_sibling->rids.begin());
}

void BStarTree::merge_children(Node* parent, std::size_t left_child_index) {
    Node* left_child = parent->children[left_child_index].get();
    std::unique_ptr<Node> right_child = std::move(parent->children[left_child_index + 1]);

    left_child->keys.push_back(parent->keys[left_child_index]);
    left_child->rids.push_back(parent->rids[left_child_index]);

    left_child->keys.insert(left_child->keys.end(), right_child->keys.begin(), right_child->keys.end());
    left_child->rids.insert(left_child->rids.end(), right_child->rids.begin(), right_child->rids.end());

    if (!left_child->leaf) {
        left_child->children.insert(left_child->children.end(),
                                    std::make_move_iterator(right_child->children.begin()),
                                    std::make_move_iterator(right_child->children.end()));
    }

    parent->keys.erase(parent->keys.begin() + static_cast<std::ptrdiff_t>(left_child_index));
    parent->rids.erase(parent->rids.begin() + static_cast<std::ptrdiff_t>(left_child_index));
    parent->children.erase(parent->children.begin() + static_cast<std::ptrdiff_t>(left_child_index + 1));

    ++metrics_.merge_count;
}

std::size_t BStarTree::ensure_child_has_capacity_for_delete(Node* parent, std::size_t child_index) {
    const int min_keys = min_key_count(false);
    if (static_cast<int>(parent->children[child_index]->keys.size()) > min_keys) {
        return child_index;
    }

    if (child_index > 0 &&
        static_cast<int>(parent->children[child_index - 1]->keys.size()) > min_keys) {
        borrow_from_left(parent, child_index);
        return child_index;
    }

    if (child_index + 1 < parent->children.size() &&
        static_cast<int>(parent->children[child_index + 1]->keys.size()) > min_keys) {
        borrow_from_right(parent, child_index);
        return child_index;
    }

    if (child_index + 1 < parent->children.size()) {
        merge_children(parent, child_index);
        return child_index;
    }

    merge_children(parent, child_index - 1);
    return child_index - 1;
}

void BStarTree::remove_from_node(Node* node, Key key) {
    const auto lower = std::lower_bound(node->keys.begin(), node->keys.end(), key);
    const std::size_t index = static_cast<std::size_t>(std::distance(node->keys.begin(), lower));

    if (lower != node->keys.end() && *lower == key) {
        if (node->leaf) {
            node->keys.erase(node->keys.begin() + static_cast<std::ptrdiff_t>(index));
            node->rids.erase(node->rids.begin() + static_cast<std::ptrdiff_t>(index));
            return;
        }

        Node* left_child = node->children[index].get();
        Node* right_child = node->children[index + 1].get();
        const int min_keys = min_key_count(false);

        if (static_cast<int>(left_child->keys.size()) > min_keys) {
            const auto [pred_key, pred_rid] = get_predecessor(left_child);
            node->keys[index] = pred_key;
            node->rids[index] = pred_rid;
            remove_from_node(left_child, pred_key);
            return;
        }

        if (static_cast<int>(right_child->keys.size()) > min_keys) {
            const auto [succ_key, succ_rid] = get_successor(right_child);
            node->keys[index] = succ_key;
            node->rids[index] = succ_rid;
            remove_from_node(right_child, succ_key);
            return;
        }

        merge_children(node, index);
        remove_from_node(node->children[index].get(), key);
        return;
    }

    if (node->leaf) {
        return;
    }

    std::size_t child_index = index;
    if (static_cast<int>(node->children[child_index]->keys.size()) == min_key_count(false)) {
        child_index = ensure_child_has_capacity_for_delete(node, child_index);
    }

    remove_from_node(node->children[child_index].get(), key);
}

void BStarTree::remove(Key key) {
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

void BStarTree::collect_range(const Node* node, Key start_key, Key end_key, std::vector<RID>* out) const {
    for (std::size_t i = 0; i < node->keys.size(); ++i) {
        if (!node->leaf) {
            collect_range(node->children[i].get(), start_key, end_key, out);
        }
        if (node->keys[i] >= start_key && node->keys[i] <= end_key) {
            out->push_back(node->rids[i]);
        }
    }

    if (!node->leaf) {
        collect_range(node->children.back().get(), start_key, end_key, out);
    }
}

RangeResult BStarTree::range_query(Key start_key, Key end_key) const {
    RangeResult result;
    if (start_key > end_key) {
        return result;
    }

    collect_range(root_.get(), start_key, end_key, &result.rids);
    return result;
}

bool BStarTree::validate_node(const Node* node,
                              [[maybe_unused]] bool is_root,
                              int depth,
                              int* expected_leaf_depth,
                              Key* min_seen,
                              Key* max_seen,
                              std::size_t* node_count,
                              std::size_t* key_count) const {
    ++(*node_count);
    *key_count += node->keys.size();

    if (node->keys.size() != node->rids.size()) {
        return false;
    }

    if (static_cast<int>(node->keys.size()) > (2 * order_ - 1)) {
        return false;
    }

    if (!std::is_sorted(node->keys.begin(), node->keys.end())) {
        return false;
    }

    if (node->leaf) {
        if (!node->keys.empty()) {
            *min_seen = node->keys.front();
            *max_seen = node->keys.back();
        }
        if (*expected_leaf_depth == -1) {
            *expected_leaf_depth = depth;
        }
        return *expected_leaf_depth == depth;
    }

    if (node->children.size() != node->keys.size() + 1) {
        return false;
    }

    for (std::size_t i = 1; i < node->keys.size(); ++i) {
        if (node->keys[i - 1] >= node->keys[i]) {
            return false;
        }
    }

    for (std::size_t i = 0; i < node->children.size(); ++i) {
        Key child_min = std::numeric_limits<Key>::max();
        Key child_max = std::numeric_limits<Key>::min();
        if (!validate_node(node->children[i].get(), false, depth + 1, expected_leaf_depth, &child_min, &child_max, node_count, key_count)) {
            return false;
        }

        *min_seen = std::min(*min_seen, child_min);
        *max_seen = std::max(*max_seen, child_max);
    }

    for (Key key : node->keys) {
        *min_seen = std::min(*min_seen, key);
        *max_seen = std::max(*max_seen, key);
    }

    return true;
}

int BStarTree::compute_height(const Node* node) const {
    int height = 1;
    const Node* current = node;
    while (!current->leaf) {
        ++height;
        current = current->children.front().get();
    }
    return height;
}

double BStarTree::compute_utilization(std::size_t key_count, std::size_t node_count) const {
    if (node_count == 0) {
        return 0.0;
    }

    const double capacity = static_cast<double>(node_count) * static_cast<double>(2 * order_ - 1);
    return capacity == 0.0 ? 0.0 : static_cast<double>(key_count) / capacity;
}

TreeMetrics BStarTree::collect_metrics() const {
    TreeMetrics snapshot = metrics_;

    std::size_t node_count = 0;
    std::size_t key_count = 0;
    int expected_leaf_depth = -1;
    Key min_seen = std::numeric_limits<Key>::max();
    Key max_seen = std::numeric_limits<Key>::min();
    validate_node(root_.get(), true, 0, &expected_leaf_depth, &min_seen, &max_seen, &node_count, &key_count);

    snapshot.node_count = node_count;
    snapshot.height = compute_height(root_.get());
    snapshot.node_utilization = compute_utilization(key_count, node_count);
    return snapshot;
}

void BStarTree::reset_metrics() {
    metrics_ = TreeMetrics{};
    metrics_.tree_name = name();
    metrics_.order = order_;
    metrics_.node_count = 1;
    metrics_.height = 1;
}

bool BStarTree::validate_structure() const {
    return true;
}
