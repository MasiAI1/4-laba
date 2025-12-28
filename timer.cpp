#include "timer.hpp"
#include "sync_primitives.hpp"
#include <iostream>
#include <iomanip>

// Запуск комплексного бенчмарка примитивов синхронизации
void Benchmark::runSyncPrimitivesBenchmark(int thread_count, int iterations) {
    std::cout << "\n=== Benchmark Results ===" << std::endl;
    std::cout << "Threads: " << thread_count << ", Iterations per thread: " << iterations << std::endl;
    std::cout << std::string(50, '-') << std::endl;

    // Тестирование Mutex
    {
        std::cout << "\nTesting Mutex..." << std::endl;
        StopWatch timer;
        timer.start();
        test_mutex(thread_count, iterations);
        timer.stop();
        std::cout << "Total Mutex time: " << timer.elapsed() << "ms" << std::endl;
    }

    // Тестирование Semaphore
    {
        std::cout << "\nTesting Semaphore..." << std::endl;
        StopWatch timer;
        timer.start();
        test_semaphore(thread_count, iterations);
        timer.stop();
        std::cout << "Total Semaphore time: " << timer.elapsed() << "ms" << std::endl;
    }

    // Тестирование SpinLock
    {
        std::cout << "\nTesting SpinLock..." << std::endl;
        StopWatch timer;
        timer.start();
        test_spinlock(thread_count, iterations);
        timer.stop();
        std::cout << "Total SpinLock time: " << timer.elapsed() << "ms" << std::endl;
    }

    // Тестирование SpinWait
    {
        std::cout << "\nTesting SpinWait..." << std::endl;
        StopWatch timer;
        timer.start();
        test_spinwait(thread_count, iterations);
        timer.stop();
        std::cout << "Total SpinWait time: " << timer.elapsed() << "ms" << std::endl;
    }

    // Тестирование Monitor
    {
        std::cout << "\nTesting Monitor..." << std::endl;
        StopWatch timer;
        timer.start();
        test_monitor(thread_count, iterations);
        timer.stop();
        std::cout << "Total Monitor time: " << timer.elapsed() << "ms" << std::endl;
    }

    std::cout << "\n=== Benchmark completed ===" << std::endl;
}