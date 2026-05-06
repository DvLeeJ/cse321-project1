#ifndef METRICS_H
#define METRICS_H

#include <cstddef>
#include <string>

struct TreeMetrics {
    std::string tree_name;
    int order = 0;
    std::size_t node_count = 0;
    std::size_t split_count = 0;
    std::size_t merge_count = 0;
    int height = 0;
    double node_utilization = 0.0;
};

struct ExperimentMetrics {
    std::string workload;
    std::string tree_name;
    int order = 0;
    std::size_t query_count = 0;
    double elapsed_ms = 0.0;
    TreeMetrics tree_metrics;
};

#endif
