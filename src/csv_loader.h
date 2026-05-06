#ifndef CSV_LOADER_H
#define CSV_LOADER_H

#include <string>
#include <vector>

#include "record.h"

std::vector<StudentRecord> load_student_records(const std::string& csv_path);

#endif
