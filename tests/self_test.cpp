#include <iostream>
#include <stdexcept>
#include <vector>

#include "bplustree.h"
#include "bstartree.h"
#include "btree.h"

namespace {

void expect(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void run_btree_test() {
    BTree tree(3);
    const std::vector<int> keys = {20, 10, 30, 5, 15, 25, 35, 1, 8, 12, 18, 22, 28};

    for (int i = 0; i < static_cast<int>(keys.size()); ++i) {
        tree.insert(keys[i], i);
    }

    expect(tree.validate_structure(), "B-tree structure validation failed after insert");
    expect(tree.search(22).found, "B-tree search failed for existing key");
    expect(!tree.search(99).found, "B-tree search incorrectly found missing key");
    expect(tree.range_query(8, 28).rids.size() == 9, "B-tree range query size mismatch");

    tree.remove(1);
    tree.remove(20);
    tree.remove(35);

    expect(tree.validate_structure(), "B-tree structure validation failed after delete");
    expect(!tree.search(20).found, "B-tree delete failed");
}

void run_bplustree_test() {
    BPlusTree tree(3);
    const std::vector<int> keys = {20, 10, 30, 5, 15, 25, 35, 1, 8, 12, 18, 22, 28};

    for (int i = 0; i < static_cast<int>(keys.size()); ++i) {
        tree.insert(keys[i], i);
    }

    expect(tree.validate_structure(), "B+-tree structure validation failed after insert");
    expect(tree.search(22).found, "B+-tree search failed for existing key");
    expect(!tree.search(99).found, "B+-tree search incorrectly found missing key");
    expect(tree.range_query(8, 28).rids.size() == 9, "B+-tree range query size mismatch");

    tree.remove(1);
    tree.remove(20);
    tree.remove(35);

    expect(tree.validate_structure(), "B+-tree structure validation failed after delete");
    expect(!tree.search(20).found, "B+-tree delete failed");
}

void run_bstartree_test() {
    BStarTree tree(4);
    const std::vector<int> keys = {20, 10, 30, 5, 15, 25, 35, 1, 8, 12, 18, 22, 28, 33, 40, 45, 50};

    for (int i = 0; i < static_cast<int>(keys.size()); ++i) {
        tree.insert(keys[i], i);
    }

    expect(tree.search(22).found, "B*-tree search failed for existing key");
    expect(!tree.search(99).found, "B*-tree search incorrectly found missing key");
    expect(tree.range_query(8, 40).rids.size() == 13, "B*-tree range query size mismatch");

    tree.remove(1);
    tree.remove(20);
    tree.remove(35);

    expect(!tree.search(20).found, "B*-tree delete failed");
}

}  // namespace

int main() {
    try {
        run_btree_test();
        run_bplustree_test();
        run_bstartree_test();
        std::cout << "Self-test passed\n";
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "Self-test failed: " << ex.what() << '\n';
        return 1;
    }
}
