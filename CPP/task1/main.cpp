#include "benchmark.h"

#include <cstdlib>
#include <iostream>
#include <string>

using namespace std;

int main(int argc, char* argv[]) {
    int threads = 4;
    int iterations = 50000;
    int barrierRounds = 1000;

    for (int i = 1; i < argc; ++i) {
        const string arg = argv[i];
        if (arg == "--threads" && i + 1 < argc) threads = atoi(argv[++i]);
        else if (arg == "--iterations" && i + 1 < argc) iterations = atoi(argv[++i]);
        else if (arg == "--barrier-rounds" && i + 1 < argc) barrierRounds = atoi(argv[++i]);
        else if (arg == "--help") {
            cout << "Использование: task1 [--threads N] [--iterations N] [--barrier-rounds N]\n";
            return 0;
        } else {
            cerr << "Неизвестный аргумент: " << arg << '\n';
            return 1;
        }
    }

    if (threads < 1 || threads > 256 || iterations < 1 || barrierRounds < 1) {
        cerr << "Параметры должны быть положительными; threads не больше 256.\n";
        return 1;
    }

    cout << "Задание 1. Генерация случайных ASCII-символов в потоках\n";
    cout << "Потоков: " << threads << ", символов на поток: " << iterations << "\n\n";

    MutexLock mutex;
    SemaphoreLock semaphore;
    SpinLock spin;
    MonitorLock monitor;

    const auto mutexResult = benchmarkLock("Mutex", mutex, threads, iterations);
    const auto semaphoreResult = benchmarkLock("Semaphore", semaphore, threads, iterations);
    const auto spinResult = benchmarkLock("SpinLock", spin, threads, iterations);
    const auto monitorResult = benchmarkLock("Monitor", monitor, threads, iterations);

    printLockResult(mutexResult);
    printLockResult(semaphoreResult);
    printLockResult(spinResult);
    printLockResult(monitorResult);

    cout << "\nОтдельные механизмы координации (их время не является прямым сравнением блокировок):\n";
    printCoordinationResult(benchmarkBarrier(threads, barrierRounds));
    printCoordinationResult(benchmarkSpinWait(threads));

    return (mutexResult.valid && semaphoreResult.valid && spinResult.valid && monitorResult.valid) ? 0 : 2;
}
