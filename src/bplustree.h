#ifndef BPLUSTREE_H
#define BPLUSTREE_H

#include <memory>
#include <string>
#include <vector>

#include "tree_common.h"

class BPlusTree final : public IndexTree {
public:
    explicit BPlusTree(int order);

    std::string name() const override;
    int order() const override;

    void insert(Key key, RID rid) override;
    SearchResult search(Key key) const override;
    void remove(Key key) override;
    RangeResult range_query(Key start_key, Key end_key) const override;

    TreeMetrics collect_metrics() const override;
    void reset_metrics() override;
    bool validate_structure() const override;

private:
    struct Node {
        explicit Node(bool leaf_node) : leaf(leaf_node) {}

        bool leaf = true;
        std::vector<Key> keys;
        std::vector<RID> rids;
        std::vector<std::unique_ptr<Node>> children;
        Node* next = nullptr;
    };

    std::unique_ptr<Node> root_;
    int order_;
    TreeMetrics metrics_;

    int min_child_count() const;
    int min_internal_key_count(bool is_root) const;
    int min_leaf_key_count(bool is_root) const;
    bool is_full(const Node& node) const;

    const Node* find_leaf(Key key) const;
    Node* find_leaf(Key key);
    SearchResult search_leaf(const Node* leaf, Key key) const;

    void insert_non_full(Node* node, Key key, RID rid);
    void split_child(Node* parent, std::size_t child_index);

    void remove_from_node(Node* node, Key key);
    void borrow_leaf_from_left(Node* parent, std::size_t child_index);
    void borrow_leaf_from_right(Node* parent, std::size_t child_index);
    void borrow_internal_from_left(Node* parent, std::size_t child_index);
    void borrow_internal_from_right(Node* parent, std::size_t child_index);
    void merge_leaf_children(Node* parent, std::size_t left_child_index);
    void merge_internal_children(Node* parent, std::size_t left_child_index);
    std::size_t ensure_child_has_capacity_for_delete(Node* parent, std::size_t child_index);

    Key leftmost_key(const Node* node) const;
    void refresh_separator_after_child_change(Node* parent, std::size_t child_index);

    bool validate_node(const Node* node,
                       bool is_root,
                       int depth,
                       int* expected_leaf_depth,
                       const Node** previous_leaf,
                       std::size_t* node_count,
                       std::size_t* key_count) const;
    int compute_height(const Node* node) const;
    double compute_utilization(std::size_t key_count, std::size_t node_count) const;
};

#endif
