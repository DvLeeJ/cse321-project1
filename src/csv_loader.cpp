#include "csv_loader.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

namespace {

std::vector<std::string> split_csv_line(const std::string& line) {
    std::vector<std::string> fields;
    std::stringstream ss(line);
    std::string field;
    while (std::getline(ss, field, ',')) {
        fields.push_back(field);
    }
    return fields;
}

}  // namespace

std::vector<StudentRecord> load_student_records(const std::string& csv_path) {
    std::ifstream input(csv_path);
    if (!input.is_open()) {
        throw std::runtime_error("Failed to open CSV file: " + csv_path);
    }

    std::vector<StudentRecord> records;
    std::string line;
    bool skipped_header = false;

    while (std::getline(input, line)) {
        if (line.empty()) {
            continue;
        }

        if (!skipped_header) {
            skipped_header = true;
            if (line.find("Student") != std::string::npos || line.find("student") != std::string::npos) {
                continue;
            }
        }

        const auto fields = split_csv_line(line);
        if (fields.size() < 6) {
            throw std::runtime_error("Malformed CSV row: " + line);
        }

        StudentRecord record;
        record.student_id = std::stoi(fields[0]);
        record.name = fields[1];
        record.gender = fields[2];
        record.gpa = std::stod(fields[3]);
        record.height = std::stod(fields[4]);
        record.weight = std::stod(fields[5]);
        records.push_back(record);
    }

    return records;
}
