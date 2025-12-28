#pragma once
#include <chrono>
#include <iostream>
#include <string>

// Класс StopWatch для точного измерения времени выполнения
class StopWatch {
private:
    std::chrono::time_point<std::chrono::high_resolution_clock> start_time;  // Время старта
    std::chrono::time_point<std::chrono::high_resolution_clock> end_time;    // Время остановки
    bool running;  // Флаг активности таймера

public:
    StopWatch() : running(false) {}

    // Запуск таймера
    void start() {
        start_time = std::chrono::high_resolution_clock::now();
        running = true;
    }

    // Остановка таймера
    void stop() {
        if (running) {
            end_time = std::chrono::high_resolution_clock::now();
            running = false;
        }
    }

    // Получение прошедшего времени в указанных единицах
    template<typename Duration = std::chrono::milliseconds>
    long long elapsed() const {
        auto end = running ? std::chrono::high_resolution_clock::now() : end_time;
        return std::chrono::duration_cast<Duration>(end - start_time).count();
    }

    // Сброс таймера
    void reset() {
        running = false;
    }
};

// Класс для проведения бенчмарков
class Benchmark {
public:
    static void runSyncPrimitivesBenchmark(int thread_count = 4, int iterations = 10000);
};