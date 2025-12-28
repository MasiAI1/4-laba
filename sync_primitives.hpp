#pragma once
#include <iostream>
#include <vector>
#include <thread>
#include <mutex>
#include <atomic>
#include <condition_variable>
#include <chrono>
#include <random>

// Класс SpinLock (спинлок) - примитив синхронизации с активным ожиданием
class SpinLock {
private:
    std::atomic_flag flag = ATOMIC_FLAG_INIT;  // Атомарный флаг для блокировки

public:
    // Блокировка: поток активно ждет, пока не получит доступ
    void lock() {
        while (flag.test_and_set(std::memory_order_acquire)) {
            // Активное ожидание (спиннинг)
        }
    }

    // Разблокировка: освобождает ресурс для других потоков
    void unlock() {
        flag.clear(std::memory_order_release);
    }
};

// Класс SpinWait - улучшенный спинлок с возможностью уступить процессор
class SpinWait {
private:
    std::atomic<bool> locked{ false };  // Атомарный флаг состояния блокировки

public:
    // Блокировка с периодическим уступанием процессора
    void lock() {
        while (locked.exchange(true, std::memory_order_acquire)) {
            while (locked.load(std::memory_order_relaxed)) {
                std::this_thread::yield();  // Уступаем процессор другим потокам
            }
        }
    }

    // Разблокировка
    void unlock() {
        locked.store(false, std::memory_order_release);
    }
};

// Класс Semaphore (семафор) - ограничивает количество одновременных доступов
class Semaphore {
private:
    std::mutex mtx;                 // Мьютекс для защиты счетчика
    std::condition_variable cv;     // Условная переменная для ожидания
    int count;                      // Счетчик доступов

public:
    // Конструктор с начальным значением счетчика
    Semaphore(int initial = 1) : count(initial) {}

    // Захват семафора (уменьшение счетчика)
    void acquire() {
        std::unique_lock<std::mutex> lock(mtx);
        cv.wait(lock, [this]() { return count > 0; });  // Ждем, пока есть доступ
        --count;  // Занимаем слот
    }

    // Освобождение семафора (увеличение счетчика)
    void release() {
        std::unique_lock<std::mutex> lock(mtx);
        ++count;        // Освобождаем слот
        cv.notify_one(); // Будим один ожидающий поток
    }
};

// Класс Barrier (барьер) - синхронизация потоков в определенной точке
class Barrier {
private:
    std::mutex mtx;                 // Мьютекс для синхронизации
    std::condition_variable cv;     // Условная переменная
    int total_threads;              // Общее количество потоков
    int waiting_threads;            // Количество ожидающих потоков
    int generation;                 // Номер поколения (для избежания ложных пробуждений)

public:
    // Конструктор с указанием количества потоков
    Barrier(int threads) : total_threads(threads), waiting_threads(0), generation(0) {}

    // Ожидание, пока все потоки не достигнут барьера
    void wait() {
        std::unique_lock<std::mutex> lock(mtx);
        int gen = generation;  // Запоминаем текущее поколение

        if (++waiting_threads == total_threads) {
            // Последний поток достиг барьера
            waiting_threads = 0;      // Сбрасываем счетчик
            ++generation;             // Переходим к следующему поколению
            cv.notify_all();          // Будим все потоки
        }
        else {
            // Ждем, пока все потоки не достигнут барьера
            cv.wait(lock, [this, gen]() { return gen != generation; });
        }
    }
};

// Класс Monitor (монитор) - комбинация мьютекса и условной переменной
class Monitor {
private:
    std::mutex mtx;                 // Мьютекс для входа в монитор
    std::condition_variable cv;     // Условная переменная для ожидания

public:
    // Вход в монитор (захват мьютекса)
    void enter() {
        mtx.lock();
    }

    // Выход из монитора (освобождение мьютекса)
    void exit() {
        mtx.unlock();
    }

    // Ожидание сигнала внутри монитора
    void wait() {
        std::unique_lock<std::mutex> lock(mtx, std::adopt_lock);
        cv.wait(lock);
        lock.release();
    }

    // Уведомление одного ожидающего потока
    void notify() {
        cv.notify_one();
    }

    // Уведомление всех ожидающих потоков
    void notifyAll() {
        cv.notify_all();
    }
};

// Функции для тестирования примитивов синхронизации
void test_mutex(int thread_count, int iterations);
void test_semaphore(int thread_count, int iterations);
void test_barrier(int thread_count, int iterations);
void test_spinlock(int thread_count, int iterations);
void test_spinwait(int thread_count, int iterations);
void test_monitor(int thread_count, int iterations);