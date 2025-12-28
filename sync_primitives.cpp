#include "sync_primitives.hpp"
#include "timer.hpp"
#include <vector>
#include <thread>
#include <mutex>
#include <iostream>

// Глобальные переменные для тестирования (имитируют общие ресурсы)
std::mutex global_mutex;           // Стандартный мьютекс для сравнения
SpinLock global_spinlock;          // Наш спинлок
SpinWait global_spinwait;          // Наш спинвэйт
Semaphore global_semaphore(1);     // Семафор с 1 разрешением (как мьютекс)
Monitor global_monitor;            // Монитор

// Тестирование стандартного мьютекса
void test_mutex(int thread_count, int iterations) {
    std::vector<std::thread> threads;  // Вектор потоков
    std::atomic<int> counter{ 0 };       // Атомарный счетчик для проверки

    // Рабочая функция для каждого потока
    auto worker = [&counter, iterations]() {
        for (int i = 0; i < iterations; ++i) {
            std::lock_guard<std::mutex> lock(global_mutex);  // Автоматическая блокировка
            // Имитация работы с общим ресурсом
            ++counter;
            // Генерация случайного символа ASCII (символы 33-126 - видимые символы)
            char random_char = static_cast<char>(33 + (std::rand() % 94));
            std::cout << random_char;  // Вывод символа (возможна гонка без синхронизации)
        }
        };

    StopWatch timer;  // Таймер для измерения производительности
    timer.start();    // Начало измерения

    // Создание и запуск потоков
    for (int i = 0; i < thread_count; ++i) {
        threads.emplace_back(worker);
    }

    // Ожидание завершения всех потоков
    for (auto& t : threads) {
        t.join();
    }

    timer.stop();  // Остановка таймера

    // Вывод результатов теста
    std::cout << "\nMutex test completed. Counter: " << counter
        << ", Time: " << timer.elapsed() << "ms\n";
}

// Тестирование семафора
void test_semaphore(int thread_count, int iterations) {
    std::vector<std::thread> threads;
    std::atomic<int> counter{ 0 };

    auto worker = [&counter, iterations]() {
        for (int i = 0; i < iterations; ++i) {
            global_semaphore.acquire();  // Захват семафора
            ++counter;
            char random_char = static_cast<char>(33 + (std::rand() % 94));
            std::cout << random_char;
            global_semaphore.release();  // Освобождение семафора
        }
        };

    StopWatch timer;
    timer.start();

    for (int i = 0; i < thread_count; ++i) {
        threads.emplace_back(worker);
    }

    for (auto& t : threads) {
        t.join();
    }

    timer.stop();
    std::cout << "\nSemaphore test completed. Counter: " << counter
        << ", Time: " << timer.elapsed() << "ms\n";
}

// Тестирование барьера
void test_barrier(int thread_count, int iterations) {
    std::vector<std::thread> threads;
    Barrier barrier(thread_count);  // Барьер на заданное количество потоков

    // Рабочая функция с идентификатором потока
    auto worker = [&barrier, iterations, thread_count](int id) {
        for (int i = 0; i < iterations; ++i) {
            char random_char = static_cast<char>(33 + (std::rand() % 94));
            std::cout << "Thread " << id << ": " << random_char << std::endl;
            barrier.wait();  // Ожидание, пока все потоки не дойдут до этой точки
        }
        };

    StopWatch timer;
    timer.start();

    // Создание потоков с передачей ID
    for (int i = 0; i < thread_count; ++i) {
        threads.emplace_back(worker, i);
    }

    for (auto& t : threads) {
        t.join();
    }

    timer.stop();
    std::cout << "\nBarrier test completed. Time: " << timer.elapsed() << "ms\n";
}

// Тестирование спинлока
void test_spinlock(int thread_count, int iterations) {
    std::vector<std::thread> threads;
    std::atomic<int> counter{ 0 };

    auto worker = [&counter, iterations]() {
        for (int i = 0; i < iterations; ++i) {
            std::lock_guard<SpinLock> lock(global_spinlock);  // Используем наш SpinLock
            ++counter;
            char random_char = static_cast<char>(33 + (std::rand() % 94));
            std::cout << random_char;
        }
        };

    StopWatch timer;
    timer.start();

    for (int i = 0; i < thread_count; ++i) {
        threads.emplace_back(worker);
    }

    for (auto& t : threads) {
        t.join();
    }

    timer.stop();
    std::cout << "\nSpinLock test completed. Counter: " << counter
        << ", Time: " << timer.elapsed() << "ms\n";
}

// Тестирование SpinWait
void test_spinwait(int thread_count, int iterations) {
    std::vector<std::thread> threads;
    std::atomic<int> counter{ 0 };

    auto worker = [&counter, iterations]() {
        for (int i = 0; i < iterations; ++i) {
            std::lock_guard<SpinWait> lock(global_spinwait);  // Используем наш SpinWait
            ++counter;
            char random_char = static_cast<char>(33 + (std::rand() % 94));
            std::cout << random_char;
        }
        };

    StopWatch timer;
    timer.start();

    for (int i = 0; i < thread_count; ++i) {
        threads.emplace_back(worker);
    }

    for (auto& t : threads) {
        t.join();
    }

    timer.stop();
    std::cout << "\nSpinWait test completed. Counter: " << counter
        << ", Time: " << timer.elapsed() << "ms\n";
}

// Тестирование монитора
void test_monitor(int thread_count, int iterations) {
    std::vector<std::thread> threads;
    std::atomic<int> counter{ 0 };

    auto worker = [&counter, iterations]() {
        for (int i = 0; i < iterations; ++i) {
            global_monitor.enter();  // Вход в монитор
            ++counter;
            char random_char = static_cast<char>(33 + (std::rand() % 94));
            std::cout << random_char;
            global_monitor.exit();   // Выход из монитора
        }
        };

    StopWatch timer;
    timer.start();

    for (int i = 0; i < thread_count; ++i) {
        threads.emplace_back(worker);
    }

    for (auto& t : threads) {
        t.join();
    }

    timer.stop();
    std::cout << "\nMonitor test completed. Counter: " << counter
        << ", Time: " << timer.elapsed() << "ms\n";
}