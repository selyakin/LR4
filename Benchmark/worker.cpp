#include "benchmark.h"

#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <string>

using namespace std;

int main(int argc, char* argv[]) {
    if (argc != 4) return 1;
    const int threads = atoi(argv[1]);
    const int iterations = atoi(argv[2]);
    const int rounds = atoi(argv[3]);

    // Один запрос — один вызов исходной функции из CPP/task1.
    string name;
    while (cin >> name) {
        double elapsed;
        if (name == "Barrier" || name == "SpinWait") {
            const auto result = name == "Barrier" ? benchmarkBarrier(threads, rounds)
                                                   : benchmarkSpinWait(threads);
            const long long expected = 1LL * threads * (name == "Barrier" ? rounds : 1);
            if (result.completedPhases != expected) return 2;
            elapsed = result.elapsedMs;
        } else {
            MutexLock mutexLock;
            SemaphoreLock semaphore;
            SpinLock spin;
            MonitorLock monitor;
            ILock* lock = nullptr;
            if (name == "Mutex") lock = &mutexLock;
            else if (name == "Semaphore") lock = &semaphore;
            else if (name == "SpinLock") lock = &spin;
            else if (name == "Monitor") lock = &monitor;
            else return 1;

            const auto result = benchmarkLock(name, *lock, threads, iterations);
            if (!result.valid || result.operations != static_cast<size_t>(threads) * iterations) return 2;
            elapsed = result.elapsedMs;
        }
        cout << setprecision(12) << elapsed << endl;
    }
}
