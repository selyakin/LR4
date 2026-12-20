#include "students.h"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <charconv>
#include <fstream>
#include <iostream>
#include <sstream>
#include <thread>

using namespace std;

namespace {
string trim(string value) {
    while (!value.empty() && isspace(static_cast<unsigned char>(value.front()))) value.erase(value.begin());
    while (!value.empty() && isspace(static_cast<unsigned char>(value.back()))) value.pop_back();
    return value;
}

vector<string> splitSemicolon(const string& line) {
    vector<string> fields;
    string field;
    bool quoted = false;
    for (size_t i = 0; i < line.size(); ++i) {
        const char ch = line[i];
        if (ch == '"') {
            if (quoted && i + 1 < line.size() && line[i + 1] == '"') {
                field.push_back('"');
                ++i;
            } else {
                quoted = !quoted;
            }
        } else if (ch == ';' && !quoted) {
            fields.push_back(trim(field));
            field.clear();
        } else {
            field.push_back(ch);
        }
    }
    if (quoted) return {};
    fields.push_back(trim(field));
    return fields;
}

bool readNumber(const string& text, int& number) {
    const char* end = text.data() + text.size();
    auto result = from_chars(text.data(), end, number);
    return result.ec == errc{} && result.ptr == end;
}

bool parseExams(const string& text, vector<Exam>& exams) {
    if (text.empty() || text.back() == ',') return false;
    istringstream input(text);
    string item;
    while (getline(input, item, ',')) {
        const auto pos = item.find(':');
        if (pos == string::npos) return false;
        Exam exam;
        exam.subject = trim(item.substr(0, pos));
        if (exam.subject.empty() || !readNumber(trim(item.substr(pos + 1)), exam.score) ||
            exam.score < 0 || exam.score > 100) return false;
        exams.push_back(exam);
    }
    return !exams.empty();
}

bool hasPerfectScore(const Student& student) {
    for (const auto& exam : student.exams) {
        if (exam.score == 100) return true;
    }
    return false;
}
}

bool loadStudents(const string& fileName, vector<Student>& students, string& error) {
    ifstream input(fileName);
    if (!input) {
        error = "Не удалось открыть файл: " + fileName;
        return false;
    }
    string line;
    if (!getline(input, line) || trim(line) != "name;age;school;exams") {
        error = "Ожидался заголовок name;age;school;exams";
        return false;
    }
    size_t lineNumber = 1;
    while (getline(input, line)) {
        ++lineNumber;
        if (trim(line).empty()) continue;
        const auto fields = splitSemicolon(line);
        Student student;
        if (fields.size() != 4 || fields[0].empty() ||
            !readNumber(fields[1], student.age) || student.age < 1 ||
            !readNumber(fields[2], student.school) || student.school < 1 ||
            !parseExams(fields[3], student.exams)) {
            error = "Некорректные данные в строке " + to_string(lineNumber);
            return false;
        }
        student.name = fields[0];
        students.push_back(student);
    }
    if (students.empty()) {
        error = "В CSV-файле нет записей о школьниках.";
        return false;
    }
    return true;
}

SchoolCounts countStudentsSequential(const vector<Student>& students) {
    SchoolCounts result;
    for (const auto& student : students) {
        if (hasPerfectScore(student)) ++result[student.school];
    }
    return result;
}

SchoolCounts countStudentsParallel(const vector<Student>& students, int threadCount) {
    if (students.empty()) return {};
    threadCount = clamp(threadCount, 1, static_cast<int>(students.size()));

    atomic<size_t> nextIndex{0};
    vector<unsigned char> matches(students.size(), 0);
    vector<thread> workers;
    workers.reserve(threadCount);
    for (int worker = 0; worker < threadCount; ++worker) {
        workers.emplace_back([&] {
            while (true) {
                const size_t i = nextIndex.fetch_add(1, memory_order_relaxed);
                if (i >= students.size()) break;
                matches[i] = hasPerfectScore(students[i]);
            }
        });
    }
    for (auto& worker : workers) worker.join();

    // У каждого ученика один признак, даже если он сдал на 100 несколько экзаменов.
    SchoolCounts result;
    for (size_t i = 0; i < matches.size(); ++i) {
        if (matches[i]) ++result[students[i].school];
    }
    return result;
}

void printTopSchools(const SchoolCounts& counts) {
    if (counts.empty()) {
        cout << "Школьников со 100 баллами не найдено.\n";
        return;
    }
    vector<pair<int, int>> schools(counts.begin(), counts.end());
    sort(schools.begin(), schools.end(), [](const auto& a, const auto& b) {
        if (a.second != b.second) return a.second > b.second;
        return a.first < b.first;
    });
    for (size_t i = 0; i < schools.size() && i < 3; ++i) {
        cout << i + 1 << ". Школа №" << schools[i].first
             << " | Стобалльников: " << schools[i].second << '\n';
    }
}
