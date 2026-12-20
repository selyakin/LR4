#include "banker.h"

using namespace std;

namespace {
bool enough(const Resources& required, const Resources& available) {
    for (size_t j = 0; j < required.size(); ++j) {
        if (required[j] > available[j]) return false;
    }
    return true;
}
}

bool Banker::isSafe(vector<int>& order) const {
    Resources work = available;
    vector<bool> finished(need.size(), false);
    order.clear();

    while (order.size() < need.size()) {
        bool progress = false;
        for (size_t i = 0; i < need.size(); ++i) {
            if (finished[i] || !enough(need[i], work)) continue;

            // Завершившийся процесс возвращает ранее выданные ресурсы.
            for (size_t j = 0; j < work.size(); ++j) work[j] += allocation[i][j];
            finished[i] = true;
            order.push_back(static_cast<int>(i));
            progress = true;
        }
        if (!progress) return false;
    }
    return true;
}

RequestResult Banker::request(int process, const Resources& amount, vector<int>& order) {
    if (!enough(amount, need[process])) return RequestResult::ExceedsNeed;
    if (!enough(amount, available)) return RequestResult::Wait;

    // Пробная выдача. При отказе восстанавливаем предыдущее состояние.
    for (size_t j = 0; j < amount.size(); ++j) {
        available[j] -= amount[j];
        allocation[process][j] += amount[j];
        need[process][j] -= amount[j];
    }
    if (isSafe(order)) return RequestResult::Granted;

    for (size_t j = 0; j < amount.size(); ++j) {
        available[j] += amount[j];
        allocation[process][j] -= amount[j];
        need[process][j] += amount[j];
    }
    return RequestResult::Unsafe;
}
