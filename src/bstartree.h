#ifndef BSTARTREE_H
#define BSTARTREE_H

#include <memory>
#include <string>
#include <vector>

#include "tree_common.h"

class BStarTree final : public IndexTree {
public:
    explicit BStarTree(int order);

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
    };

    std::unique_ptr<Node> root_;
    int order_;
    TreeMetrics metrics_;

    bool is_full(const Node& node) const;
    int min_child_count() const;
    int min_key_count(bool is_root) const;

    SearchResult search_node(const Node* node, Key key) const;
    std::pair<Key, RID> get_predecessor(const Node* node) const;
    std::pair<Key, RID> get_successor(const Node* node) const;
    std::size_t find_child_index(const Node* node, Key key) const;

    void insert_non_full(Node* node, Key key, RID rid);
    void split_child(Node* parent, std::size_t child_index);
    bool redistribute_before_split(Node* parent, std::size_t child_index);
    bool redistribute_with_left(Node* parent, std::size_t child_index);
    bool redistribute_with_right(Node* parent, std::size_t child_index);
    void split_two_to_three(Node* parent, std::size_t left_child_index);

    void remove_from_node(Node* node, Key key);
    void borrow_from_left(Node* parent, std::size_t child_index);
    void borrow_from_right(Node* parent, std::size_t child_index);
    void merge_children(Node* parent, std::size_t left_child_index);
    std::size_t ensure_child_has_capacity_for_delete(Node* parent, std::size_t child_index);
    void collect_range(const Node* node, Key start_key, Key end_key, std::vector<RID>* out) const;

    bool validate_node(const Node* node,
                       bool is_root,
                       int depth,
                       int* expected_leaf_depth,
                       Key* min_seen,
                       Key* max_seen,
                       std::size_t* node_count,
                       std::size_t* key_count) const;
    int compute_height(const Node* node) const;
    double compute_utilization(std::size_t key_count, std::size_t node_count) const;
};

#endif
