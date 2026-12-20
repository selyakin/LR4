#include "scenario.h"

#include <fstream>
#include <iostream>

using namespace std;

namespace {
bool readResources(istream& input, Resources& values, int count) {
    values.resize(count);
    for (auto& value : values) {
        if (!(input >> value) || value < 0 || value > 2147483647) return false;
    }
    return true;
}

void printOrder(const vector<int>& order) {
    cout << "Безопасная последовательность: ";
    for (size_t i = 0; i < order.size(); ++i) {
        if (i > 0) cout << " -> ";
        cout << 'P' << order[i];
    }
    cout << '\n';
}
}

bool loadScenario(const string& fileName, ScenarioConfig& config, string& error) {
    ifstream input(fileName);
    if (!input) {
        error = "Не удалось открыть файл: " + fileName;
        return false;
    }

    int n, m;
    if (!(input >> n >> m) || n < 1 || n > 1000 || m < 1 || m > 1000) {
        error = "Некорректное число процессов или типов ресурсов.";
        return false;
    }

    Banker& bank = config.bank;
    if (!readResources(input, bank.available, m)) {
        error = "Ошибка в векторе Available.";
        return false;
    }
    bank.allocation.resize(n);
    for (auto& row : bank.allocation) {
        if (!readResources(input, row, m)) {
            error = "Ошибка в матрице Allocation.";
            return false;
        }
    }

    bank.need.resize(n);
    for (int i = 0; i < n; ++i) {
        Resources maximum;
        if (!readResources(input, maximum, m)) {
            error = "Ошибка в матрице Max.";
            return false;
        }
        bank.need[i].resize(m);
        for (int j = 0; j < m; ++j) {
            if (bank.allocation[i][j] > maximum[j]) {
                error = "Выдано больше максимума для P" + to_string(i);
                return false;
            }
            bank.need[i][j] = maximum[j] - bank.allocation[i][j];
        }
    }

    int count;
    if (!(input >> count) || count < 0) {
        error = "Некорректное количество запросов.";
        return false;
    }
    config.requests.clear();
    for (int i = 0; i < count; ++i) {
        Request request;
        if (!(input >> request.process) || request.process < 0 || request.process >= n ||
            !readResources(input, request.amount, m)) {
            error = "Ошибка в запросе №" + to_string(i + 1);
            return false;
        }
        config.requests.push_back(request);
    }
    return true;
}

void runScenario(ScenarioConfig& config) {
    Banker& bank = config.bank;
    vector<int> order;
    cout << "Процессов: " << bank.need.size() << " | Типов ресурсов: " << bank.available.size() << '\n';
    if (!bank.isSafe(order)) {
        cout << "Состояние небезопасно. Безопасной последовательности нет.\n";
        return;
    }
    printOrder(order);
    for (const auto& request : config.requests) {
        cout << "\nЗапрос P" << request.process << ":";
        for (auto value : request.amount) cout << ' ' << value;
        cout << '\n';
        switch (bank.request(request.process, request.amount, order)) {
            case RequestResult::Granted:
                cout << "Запрос удовлетворён.\n";
                printOrder(order);
                break;
            case RequestResult::ExceedsNeed:
                cout << "Отказ: превышена потребность процесса.\n";
                break;
            case RequestResult::Wait:
                cout << "Ожидание: недостаточно свободных ресурсов.\n";
                break;
            case RequestResult::Unsafe:
                cout << "Отказ: выдача приведёт к небезопасному состоянию.\n";
                break;
        }
    }
}
