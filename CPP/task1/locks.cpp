#include "locks.h"
#include <thread>

using namespace std;

void MutexLock::lock() { mutex_.lock(); }
void MutexLock::unlock() { mutex_.unlock(); }

void SemaphoreLock::lock() { semaphore_.acquire(); }
void SemaphoreLock::unlock() { semaphore_.release(); }

void SpinLock::lock() {
    while (flag_.test_and_set(memory_order_acquire)) {
        this_thread::yield();
    }
}

void SpinLock::unlock() {
    flag_.clear(memory_order_release);
}

void MonitorLock::lock() {
    unique_lock<mutex> lock(mutex_);
    condition_.wait(lock, [this] { return !occupied_; });
    occupied_ = true;
}

void MonitorLock::unlock() {
    {
        lock_guard<mutex> lock(mutex_);
        occupied_ = false;
    }
    condition_.notify_one();
}
