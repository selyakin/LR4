#include "benchmark.h"

#include <atomic>
#include <barrier>
#include <chrono>
#include <iostream>
#include <random>
#include <thread>
#include <vector>

using namespace std;

using Clock = chrono::steady_clock;

namespace {
class LockGuard {
private:
    ILock& lock_;
public:
    explicit LockGuard(ILock& lock) : lock_(lock) { lock_.lock(); }
    ~LockGuard() { lock_.unlock(); }
    LockGuard(const LockGuard&) = delete;
    LockGuard& operator=(const LockGuard&) = delete;
};
}

LockBenchmarkResult benchmarkLock(const string& name, ILock& lock,
                                  int threads, int iterations) {
    string sharedText;
    sharedText.reserve(static_cast<size_t>(threads) * static_cast<size_t>(iterations));
    barrier startGate(threads + 1);
    vector<thread> workers;
    workers.reserve(static_cast<size_t>(threads));

    for (int workerId = 0; workerId < threads; ++workerId) {
        workers.emplace_back([&, workerId] {
            const auto seed = static_cast<unsigned int>(
                Clock::now().time_since_epoch().count() + workerId * 7919);
            mt19937 generator(seed);
            uniform_int_distribution<int> distribution(33, 126);
            startGate.arrive_and_wait();

            for (int i = 0; i < iterations; ++i) {
                const char value = static_cast<char>(distribution(generator));
                LockGuard guard(lock);
                sharedText.push_back(value);
            }
        });
    }

    const auto started = Clock::now();
    startGate.arrive_and_wait();
    for (auto& worker : workers) worker.join();
    const auto finished = Clock::now();

    bool valid = sharedText.size() == static_cast<size_t>(threads) *
                                      static_cast<size_t>(iterations);
    for (unsigned char value : sharedText) {
        if (value < 33 || value > 126) {
            valid = false;
            break;
        }
    }

    return {name, sharedText.size(),
            chrono::duration<double, milli>(finished - started).count(), valid};
}

CoordinationBenchmarkResult benchmarkBarrier(int threads, int rounds) {
    barrier syncPoint(threads + 1);
    vector<thread> workers;
    workers.reserve(static_cast<size_t>(threads));

    for (int i = 0; i < threads; ++i) {
        workers.emplace_back([&] {
            for (int round = 0; round < rounds; ++round) syncPoint.arrive_and_wait();
        });
    }

    const auto started = Clock::now();
    for (int round = 0; round < rounds; ++round) syncPoint.arrive_and_wait();
    for (auto& worker : workers) worker.join();
    const auto finished = Clock::now();

    return {"Barrier", static_cast<long long>(threads) * rounds,
            chrono::duration<double, milli>(finished - started).count()};
}

CoordinationBenchmarkResult benchmarkSpinWait(int threads) {
    atomic<bool> release{false};
    atomic<int> ready{0};
    atomic<int> completed{0};
    vector<thread> workers;
    workers.reserve(static_cast<size_t>(threads));

    for (int i = 0; i < threads; ++i) {
        workers.emplace_back([&] {
            ready.fetch_add(1, memory_order_release);
            while (!release.load(memory_order_acquire)) this_thread::yield();
            completed.fetch_add(1, memory_order_relaxed);
        });
    }

    while (ready.load(memory_order_acquire) != threads) this_thread::yield();
    const auto started = Clock::now();
    release.store(true, memory_order_release);
    while (completed.load(memory_order_acquire) != threads) this_thread::yield();
    for (auto& worker : workers) worker.join();
    const auto finished = Clock::now();

    return {"SpinWait", threads,
            chrono::duration<double, milli>(finished - started).count()};
}

void printLockResult(const LockBenchmarkResult& result) {
    cout << result.name << ": операций=" << result.operations
              << ", время=" << result.elapsedMs << " мс, проверка="
              << (result.valid ? "OK" : "ОШИБКА") << '\n';
}

void printCoordinationResult(const CoordinationBenchmarkResult& result) {
    cout << result.name << ": завершено фаз/потоков=" << result.completedPhases
              << ", время=" << result.elapsedMs << " мс\n";
}
