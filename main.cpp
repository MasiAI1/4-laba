#include "sync_primitives.hpp"
#include "bank_operation.hpp"
#include "bankers_algorithm.hpp"
#include "timer.hpp"
#include <iostream>
#include <iomanip>
#include <vector>

// Демонстрация работы примитивов синхронизации (Задача 1)
void demonstrateSyncPrimitives() {
    std::cout << "\n=== Synchronization Primitives Demonstration ===\n";

    int thread_count = 4;     // Количество потоков
    int iterations = 100;     // Итераций на поток

    std::cout << "\n1. Testing Mutex:\n";
    test_mutex(thread_count, iterations);

    std::cout << "\n2. Testing Semaphore:\n";
    test_semaphore(thread_count, iterations);

    std::cout << "\n3. Testing Barrier:\n";
    test_barrier(thread_count, 5);  // Меньше итераций для наглядности

    std::cout << "\n4. Testing SpinLock:\n";
    test_spinlock(thread_count, iterations);

    std::cout << "\n5. Testing SpinWait:\n";
    test_spinwait(thread_count, iterations);

    std::cout << "\n6. Testing Monitor:\n";
    test_monitor(thread_count, iterations);
}

// Демонстрация обработки банковских операций (Задача 2)
void demonstrateBankOperations() {
    std::cout << "\n=== Bank Operations Processing ===\n";

    BankDataProcessor processor;  // Создаем процессор данных

    int data_size = 100000;  // Количество тестовых операций
    std::cout << "\nGenerating " << data_size << " test operations...\n";
    processor.generateTestData(data_size);  // Генерируем данные

    // Параметры для поиска
    std::string target_operation = "payment";    // Тип операции для поиска
    std::string start_date = "2023-01-01";      // Начальная дата
    std::string end_date = "2024-12-31";        // Конечная дата

    // --- ОДНОПОТОЧНАЯ ОБРАБОТКА ---
    std::cout << "\nSingle-threaded processing...\n";
    StopWatch timer1;
    timer1.start();  // Запуск таймера

    // Выполняем расчет
    double single_thread_result = processor.calculateSumSingleThread(
        target_operation, start_date, end_date);

    timer1.stop();  // Остановка таймера
    long long single_time = timer1.elapsed();  // Получаем время

    // Вывод результатов однопоточной обработки
    std::cout << "Sum of '" << target_operation << "' operations from "
        << start_date << " to " << end_date << ":\n";
    std::cout << "Result: " << std::fixed << std::setprecision(2)
        << single_thread_result << std::endl;
    std::cout << "Time: " << single_time << "ms\n";

    // --- МНОГОПОТОЧНАЯ ОБРАБОТКА ---
    int thread_count = 4;  // Количество потоков
    std::cout << "\nMulti-threaded processing (" << thread_count << " threads)...\n";
    StopWatch timer2;
    timer2.start();

    // Выполняем расчет в нескольких потоках
    double multi_thread_result = processor.calculateSumMultiThread(
        target_operation, start_date, end_date, thread_count);

    timer2.stop();
    long long multi_time = timer2.elapsed();

    // Вывод результатов многопоточной обработки
    std::cout << "Result: " << std::fixed << std::setprecision(2)
        << multi_thread_result << std::endl;
    std::cout << "Time: " << multi_time << "ms\n";

    // --- СРАВНЕНИЕ РЕЗУЛЬТАТОВ ---
    std::cout << "\n=== Results Comparison ===\n";
    std::cout << "Single-threaded result: " << single_thread_result << std::endl;
    std::cout << "Multi-threaded result: " << multi_thread_result << std::endl;
    std::cout << "Difference: " << std::abs(single_thread_result - multi_thread_result)
        << std::endl;

    // --- РАСЧЕТ УСКОРЕНИЯ ---
    if (multi_time > 0) {
        double speedup = static_cast<double>(single_time) / static_cast<double>(multi_time);
        std::cout << "Speedup: " << std::fixed << std::setprecision(2) << speedup << "x\n";
    }
    else {
        std::cout << "Speedup: N/A (multi-threaded time is zero)\n";
    }
}

// Функция для комплексного бенчмарка
void runComprehensiveBenchmark() {
    std::cout << "Running comprehensive benchmark...\n";

    // Тестирование с разным количеством потоков
    std::vector<int> thread_counts = { 1, 2, 4, 8, 16 };  // Количество потоков для теста
    std::vector<int> iterations = { 1000, 5000, 10000 };  // Количество итераций для теста

    // Цикл по разному количеству итераций
    for (int iter : iterations) {
        std::cout << "\n\n=== Benchmark with " << iter << " iterations ===\n";

        // Цикл по разному количеству потоков
        for (int threads : thread_counts) {
            std::cout << "\n--- " << threads << " threads ---\n";
            Benchmark::runSyncPrimitivesBenchmark(threads, iter);
        }
    }
}

// Главная функция программы
int main() {
    // Инициализация генератора случайных чисел
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    std::cout << "Laboratory Work #4: Multithreading\n";
    std::cout << "====================================\n";

    int choice;
    do {
        std::cout << "\nMenu:\n";
        std::cout << "1. Demonstrate synchronization primitives\n";
        std::cout << "2. Process bank operations\n";
        std::cout << "3. Run single benchmark test\n";
        std::cout << "4. Run comprehensive benchmark\n";
        std::cout << "5. Demonstrate Banker's algorithm\n";  // НОВЫЙ ПУНКТ
        std::cout << "6. Exit\n";  // Изменил с 5 на 6
        std::cout << "Choice: ";
        std::cin >> choice;

        switch (choice) {
        case 1:
            demonstrateSyncPrimitives();
            break;
        case 2:
            demonstrateBankOperations();
            break;
        case 3:
            Benchmark::runSyncPrimitivesBenchmark(4, 1000);
            break;
        case 4:
            runComprehensiveBenchmark();
            break;
        case 5:  // НОВЫЙ CASE
            demonstrateBankersAlgorithm();
            break;
        case 6:  // Изменил с 5 на 6
            std::cout << "Exiting...\n";
            break;
        default:
            std::cout << "Invalid choice. Try again.\n";
        }
    } while (choice != 6);  // Изменил с 5 на 6

    return 0;
}