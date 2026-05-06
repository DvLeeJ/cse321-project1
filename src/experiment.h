#ifndef EXPERIMENT_H
#define EXPERIMENT_H

#include <string>
#include <vector>

#include "record.h"
#include "tree_common.h"

void print_dataset_summary(const std::vector<StudentRecord>& records);
void run_insertion_experiment(const std::string& tree_type, int order, const std::vector<StudentRecord>& records);
void run_point_search_experiment(const std::string& tree_type, int order, std::size_t sample_size, const std::vector<StudentRecord>& records);
void run_range_query_experiment(const std::string& tree_type, int order, Key start_key, Key end_key, const std::vector<StudentRecord>& records);
void run_deletion_experiment(const std::string& tree_type, int order, std::size_t delete_count, const std::vector<StudentRecord>& records);
void run_all_default_experiments(const std::vector<StudentRecord>& records);

#endif
