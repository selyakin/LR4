#include "scenario.h"

#include <iostream>
#include <string>

using namespace std;

int main(int argc, char* argv[]) {
    string fileName = "bank.txt";
    for (int i = 1; i < argc; ++i) {
        const string arg = argv[i];
        if (arg == "--file" && i + 1 < argc) fileName = argv[++i];
        else if (arg == "--help") {
            cout << "Использование: ./code [--file bank.txt]\n";
            return 0;
        } else {
            cerr << "Неизвестный аргумент: " << arg << '\n';
            return 1;
        }
    }

    ScenarioConfig config;
    string error;
    if (!loadScenario(fileName, config, error)) {
        cerr << "Ошибка загрузки: " << error << '\n';
        return 1;
    }

    cout << "Задание 3. Алгоритм банкира\n";
    runScenario(config);
    return 0;
}
