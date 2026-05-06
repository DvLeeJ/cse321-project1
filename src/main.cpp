#include <exception>
#include <iostream>
#include <string>
#include <vector>

#include "config.h"
#include "csv_loader.h"
#include "experiment.h"

namespace {

void print_usage() {
    std::cout
        << "Usage:\n"
        << "  ./cse321_project1 summary\n"
        << "  ./cse321_project1 insert <tree> <order>\n"
        << "  ./cse321_project1 search <tree> <order> [sample_size]\n"
        << "  ./cse321_project1 range <tree> <order> <start_key> <end_key>\n"
        << "  ./cse321_project1 delete <tree> <order> [delete_count]\n"
        << "  ./cse321_project1 all\n"
        << "\n"
        << "tree := btree | bplustree | bstartree\n";
}

int parse_int(const std::string& text, const std::string& label) {
    try {
        return std::stoi(text);
    } catch (const std::exception&) {
        throw std::invalid_argument("Invalid integer for " + label + ": " + text);
    }
}

}  // namespace

int main(int argc, char* argv[]) {
    try {
        const auto records = load_student_records(config::kDataPath);

        if (argc < 2) {
            print_usage();
            return 1;
        }

        const std::string command = argv[1];

        if (command == "summary") {
            print_dataset_summary(records);
            return 0;
        }

        if (command == "all") {
            run_all_default_experiments(records);
            return 0;
        }

        if (argc < 4) {
            print_usage();
            return 1;
        }

        const std::string tree_type = argv[2];
        const int order = parse_int(argv[3], "order");

        if (command == "insert") {
            run_insertion_experiment(tree_type, order, records);
            return 0;
        }

        if (command == "search") {
            const std::size_t sample_size = static_cast<std::size_t>(
                argc >= 5 ? parse_int(argv[4], "sample_size") : config::kDefaultSearchSampleSize);
            run_point_search_experiment(tree_type, order, sample_size, records);
            return 0;
        }

        if (command == "range") {
            if (argc < 6) {
                print_usage();
                return 1;
            }
            const Key start_key = parse_int(argv[4], "start_key");
            const Key end_key = parse_int(argv[5], "end_key");
            run_range_query_experiment(tree_type, order, start_key, end_key, records);
            return 0;
        }

        if (command == "delete") {
            const std::size_t delete_count = static_cast<std::size_t>(
                argc >= 5 ? parse_int(argv[4], "delete_count") : config::kDefaultDeleteCount);
            run_deletion_experiment(tree_type, order, delete_count, records);
            return 0;
        }

        print_usage();
        return 1;
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << '\n';
        return 1;
    }
}
