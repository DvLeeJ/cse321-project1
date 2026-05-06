#ifndef TREE_COMMON_H
#define TREE_COMMON_H

#include <memory>
#include <string>
#include <vector>

#include "metrics.h"

using Key = int;
using RID = int;

struct SearchResult {
    bool found = false;
    RID rid = -1;
};

struct RangeResult {
    std::vector<RID> rids;
};

class IndexTree {
public:
    virtual ~IndexTree() = default;

    virtual std::string name() const = 0;
    virtual int order() const = 0;

    virtual void insert(Key key, RID rid) = 0;
    virtual SearchResult search(Key key) const = 0;
    virtual void remove(Key key) = 0;
    virtual RangeResult range_query(Key start_key, Key end_key) const = 0;

    virtual TreeMetrics collect_metrics() const = 0;
    virtual void reset_metrics() = 0;
    virtual bool validate_structure() const = 0;
};

std::unique_ptr<IndexTree> make_tree(const std::string& tree_type, int order);

#endif
