#ifndef RECORD_H
#define RECORD_H

#include <string>

struct StudentRecord {
    int student_id = 0;
    std::string name;
    std::string gender;
    double gpa = 0.0;
    double height = 0.0;
    double weight = 0.0;
};

#endif
