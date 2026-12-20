#include "students.h"

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

using namespace std;

int main(int argc, char* argv[]) {
    string fileName = "students.csv";
    int threadCount = 4;

    for (int i = 1; i < argc; ++i) {
        const string arg = argv[i];
        if (arg == "--file" && i + 1 < argc) fileName = argv[++i];
        else if (arg == "--threads" && i + 1 < argc) threadCount = atoi(argv[++i]);
        else if (arg == "--help") {
            cout << "Использование: task2 [--file students.csv] [--threads N]\n";
            return 0;
        } else {
            cerr << "Неизвестный аргумент: " << arg << '\n';
            return 1;
        }
    }
    if (threadCount < 1 || threadCount > 256) {
        cerr << "Количество потоков должно быть от 1 до 256.\n";
        return 1;
    }

    vector<Student> students;
    string error;
    if (!loadStudents(fileName, students, error)) {
        cerr << "Ошибка загрузки CSV: " << error << '\n';
        return 1;
    }

    if (students.size() < static_cast<size_t>(threadCount)) threadCount = static_cast<int>(students.size());

    const auto sequentialStart = chrono::steady_clock::now();
    const auto sequential = countStudentsSequential(students);
    const auto sequentialEnd = chrono::steady_clock::now();

    const auto parallelStart = chrono::steady_clock::now();
    const auto parallel = countStudentsParallel(students, threadCount);
    const auto parallelEnd = chrono::steady_clock::now();

    cout << "Задание 2. ТОП-3 школы по количеству стобалльников ЕГЭ\n";
    cout << "Файл: " << fileName << " | Загружено школьников: " << students.size() << '\n';
    cout << "\nПоследовательный поиск (школ: " << sequential.size() << "):\n";
    printTopSchools(sequential);
    cout << "Время: " << chrono::duration<double, milli>(sequentialEnd - sequentialStart).count() << " мс\n";

    cout << "\nПараллельный поиск (потоков: " << threadCount << ", школ: " << parallel.size() << "):\n";
    printTopSchools(parallel);
    cout << "Время: " << chrono::duration<double, milli>(parallelEnd - parallelStart).count() << " мс\n";

    if (sequential != parallel) {
        cerr << "Ошибка: последовательный и параллельный результаты различаются.\n";
        return 2;
    }
    cout << "\nПроверка: результаты совпадают.\n";
    return 0;
}
