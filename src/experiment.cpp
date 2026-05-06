#include "experiment.h"

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <unordered_set>

#include "config.h"
#include "timer.h"
#include "validator.h"

namespace {

std::string make_result_path(const std::string& directory, const std::string& tree_type, int order) {
    return directory + tree_type + "_d" + std::to_string(order) + ".csv";
}

void write_single_csv_row(const std::string& path, const std::string& header, const std::string& row) {
    std::ofstream output(path, std::ios::trunc);
    output << header << '\n';
    output << row << '\n';
}

void build_tree(IndexTree* tree, const std::vector<StudentRecord>& records) {
    for (std::size_t rid = 0; rid < records.size(); ++rid) {
        tree->insert(records[rid].student_id, static_cast<RID>(rid));
    }
}

std::vector<Key> sample_student_ids(const std::vector<StudentRecord>& records, std::size_t sample_size) {
    sample_size = std::min(sample_size, records.size());

    std::vector<std::size_t> indices(records.size());
    for (std::size_t i = 0; i < records.size(); ++i) {
        indices[i] = i;
    }

    std::mt19937 rng(config::kDefaultRandomSeed);
    std::shuffle(indices.begin(), indices.end(), rng);

    std::vector<Key> keys;
    keys.reserve(sample_size);
    for (std::size_t i = 0; i < sample_size; ++i) {
        keys.push_back(records[indices[i]].student_id);
    }
    return keys;
}

std::vector<Key> sample_deletion_ids(const std::vector<StudentRecord>& records, std::size_t delete_count) {
    return sample_student_ids(records, delete_count);
}

}  // namespace

void print_dataset_summary(const std::vector<StudentRecord>& records) {
    std::cout << "Loaded records: " << records.size() << '\n';
    if (!records.empty()) {
        std::cout << "First student ID: " << records.front().student_id << '\n';
        std::cout << "Last student ID: " << records.back().student_id << '\n';
    }
}

void run_insertion_experiment(const std::string& tree_type, int order, const std::vector<StudentRecord>& records) {
    auto tree = make_tree(tree_type, order);
    tree->reset_metrics();

    ScopedTimer timer;
    build_tree(tree.get(), records);
    const double elapsed_ms = timer.elapsed_ms();
    require_valid_tree(*tree);
    const TreeMetrics metrics = tree->collect_metrics();

    std::ostringstream row;
    row << metrics.tree_name << ','
        << metrics.order << ','
        << records.size() << ','
        << std::fixed << std::setprecision(6)
        << elapsed_ms << ','
        << metrics.node_count << ','
        << metrics.split_count << ','
        << metrics.merge_count << ','
        << metrics.height << ','
        << metrics.node_utilization;

    write_single_csv_row(
        make_result_path(config::kResultsInsertionDir, tree_type, order),
        "tree,order,record_count,total_elapsed_ms,node_count,split_count,merge_count,height,node_utilization",
        row.str());

    std::cout << "[insert] tree=" << tree_type
              << ", order=" << order
              << ", records=" << records.size()
              << ", elapsed_ms=" << elapsed_ms
              << ", splits=" << metrics.split_count
              << ", utilization=" << metrics.node_utilization << '\n';
}

void run_point_search_experiment(const std::string& tree_type, int order, std::size_t sample_size, const std::vector<StudentRecord>& records) {
    auto tree = make_tree(tree_type, order);
    tree->reset_metrics();
    build_tree(tree.get(), records);
    require_valid_tree(*tree);

    const auto keys = sample_student_ids(records, sample_size);
    ScopedTimer timer;
    std::size_t found_count = 0;
    for (const Key key : keys) {
        const auto result = tree->search(key);
        if (result.found) {
            ++found_count;
        }
    }
    const double elapsed_ms = timer.elapsed_ms();
    const double mean_ms = keys.empty() ? 0.0 : elapsed_ms / static_cast<double>(keys.size());

    std::ostringstream row;
    row << tree_type << ','
        << order << ','
        << keys.size() << ','
        << found_count << ','
        << std::fixed << std::setprecision(6) << elapsed_ms << ','
        << mean_ms;
    write_single_csv_row(
        make_result_path(config::kResultsSearchDir, tree_type, order),
        "tree,order,query_count,found_count,total_elapsed_ms,mean_elapsed_ms",
        row.str());

    std::cout << "[search] tree=" << tree_type
              << ", order=" << order
              << ", queries=" << keys.size()
              << ", found=" << found_count
              << ", mean_ms=" << mean_ms << '\n';
}

void run_range_query_experiment(const std::string& tree_type, int order, Key start_key, Key end_key, const std::vector<StudentRecord>& records) {
    auto tree = make_tree(tree_type, order);
    tree->reset_metrics();
    build_tree(tree.get(), records);
    require_valid_tree(*tree);

    ScopedTimer timer;
    const RangeResult result = tree->range_query(start_key, end_key);

    double gpa_sum = 0.0;
    double height_sum = 0.0;
    std::size_t male_count = 0;
    for (const RID rid : result.rids) {
        const StudentRecord& record = records[static_cast<std::size_t>(rid)];
        if (record.gender == "Male") {
            gpa_sum += record.gpa;
            height_sum += record.height;
            ++male_count;
        }
    }
    const double elapsed_ms = timer.elapsed_ms();
    const double avg_gpa = male_count == 0 ? 0.0 : gpa_sum / static_cast<double>(male_count);
    const double avg_height = male_count == 0 ? 0.0 : height_sum / static_cast<double>(male_count);

    std::ostringstream row;
    row << tree_type << ','
        << order << ','
        << start_key << ','
        << end_key << ','
        << result.rids.size() << ','
        << male_count << ','
        << std::fixed << std::setprecision(6)
        << avg_gpa << ','
        << avg_height << ','
        << elapsed_ms;
    write_single_csv_row(
        make_result_path(config::kResultsRangeQueryDir, tree_type, order),
        "tree,order,start_key,end_key,matching_rids,male_count,avg_gpa,avg_height,total_elapsed_ms",
        row.str());

    std::cout << "[range] tree=" << tree_type
              << ", order=" << order
              << ", matches=" << result.rids.size()
              << ", male_count=" << male_count
              << ", elapsed_ms=" << elapsed_ms << '\n';
}

void run_deletion_experiment(const std::string& tree_type, int order, std::size_t delete_count, const std::vector<StudentRecord>& records) {
    auto tree = make_tree(tree_type, order);
    tree->reset_metrics();
    build_tree(tree.get(), records);
    require_valid_tree(*tree);

    const auto keys = sample_deletion_ids(records, delete_count);
    ScopedTimer timer;
    for (const Key key : keys) {
        tree->remove(key);
    }
    const double elapsed_ms = timer.elapsed_ms();
    require_valid_tree(*tree);
    const TreeMetrics metrics = tree->collect_metrics();

    std::ostringstream row;
    row << tree_type << ','
        << order << ','
        << keys.size() << ','
        << std::fixed << std::setprecision(6)
        << elapsed_ms << ','
        << metrics.node_count << ','
        << metrics.split_count << ','
        << metrics.merge_count << ','
        << metrics.height << ','
        << metrics.node_utilization;
    write_single_csv_row(
        make_result_path(config::kResultsDeletionDir, tree_type, order),
        "tree,order,delete_count,total_elapsed_ms,node_count,split_count,merge_count,height,node_utilization",
        row.str());

    std::cout << "[delete] tree=" << tree_type
              << ", order=" << order
              << ", delete_count=" << keys.size()
              << ", elapsed_ms=" << elapsed_ms
              << ", merges=" << metrics.merge_count << '\n';
}

void run_all_default_experiments(const std::vector<StudentRecord>& records) {
    const std::vector<std::string> tree_types = {"btree", "bplustree", "bstartree"};
    for (const auto& tree_type : tree_types) {
        for (const int order : config::kDefaultOrders) {
            run_insertion_experiment(tree_type, order, records);
            run_point_search_experiment(tree_type, order, config::kDefaultSearchSampleSize, records);
            run_range_query_experiment(tree_type, order, 202000000, 202100000, records);
            run_deletion_experiment(tree_type, order, config::kDefaultDeleteCount, records);
        }
    }
}
