#pragma once

#include <map>
#include <string>
#include <vector>

struct Exam {
    std::string subject;
    int score;
};

struct Student {
    std::string name;
    int age;
    int school;
    std::vector<Exam> exams;
};

using SchoolCounts = std::map<int, int>;

bool loadStudents(const std::string& fileName, std::vector<Student>& students, std::string& error);
SchoolCounts countStudentsSequential(const std::vector<Student>& students);
SchoolCounts countStudentsParallel(const std::vector<Student>& students, int threadCount);
void printTopSchools(const SchoolCounts& counts);
