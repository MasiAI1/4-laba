#include "bank_operation.hpp"
#include <sstream>
#include <iomanip>
#include <ctime>
#include <random>
#include <algorithm>

// Парсинг строки даты в структуру tm
std::tm BankDataProcessor::parseDate(const std::string& date_str) const {
    std::tm tm = {};
    std::istringstream ss(date_str);
    ss >> std::get_time(&tm, "%Y-%m-%d");  // Парсинг формата ГГГГ-ММ-ДД
    return tm;
}

// Проверка, находится ли дата в заданном диапазоне
bool BankDataProcessor::isDateInRange(const std::string& date_str,
    const std::string& start_date,
    const std::string& end_date) const {
    // Парсим все три даты
    std::tm date_tm = parseDate(date_str);
    std::tm start_tm = parseDate(start_date);
    std::tm end_tm = parseDate(end_date);

    // Преобразуем в time_t для сравнения
    std::time_t date_time = std::mktime(&date_tm);
    std::time_t start_time = std::mktime(&start_tm);
    std::time_t end_time = std::mktime(&end_tm);

    // Проверяем, находится ли дата в диапазоне
    return (date_time >= start_time && date_time <= end_time);
}

// Генерация тестовых данных для демонстрации
void BankDataProcessor::generateTestData(int count) {
    operations.clear();  // Очищаем предыдущие данные

    // Тестовые данные (английские имена)
    std::vector<std::string> names = {
        "Ivanov Ivan Ivanovich",
        "Petrov Petr Petrovich",
        "Sidorova Anna Sergeevna",
        "Kuznetsov Alexey Vladimirovich",
        "Smirnova Elena Nikolaevna"
    };

    // Типы операций на английском
    std::vector<std::string> operation_types = {
        "deposit", "withdrawal", "transfer", "payment"
    };

    // Инициализация генератора случайных чисел
    std::random_device rd;
    std::mt19937 gen(rd());

    // Распределения для случайных значений
    std::uniform_int_distribution<size_t> name_dist(0, names.size() - 1);
    std::uniform_int_distribution<size_t> op_dist(0, operation_types.size() - 1);
    std::uniform_int_distribution<> amount_dist(100, 10000);  // Суммы от 100 до 10000
    std::uniform_int_distribution<> year_dist(2023, 2024);    // Годы 2023-2024
    std::uniform_int_distribution<> month_dist(1, 12);        // Месяцы 1-12
    std::uniform_int_distribution<> day_dist(1, 28);          // Дни 1-28

    // Генерация заданного количества операций
    for (int i = 0; i < count; ++i) {
        // Генерация номера карты
        std::string card_number = "****-****-****-" +
            std::to_string(1000 + (i % 9000));

        // Генерация случайной даты
        int year = year_dist(gen);
        int month = month_dist(gen);
        int day = day_dist(gen);
        std::string date = std::to_string(year) + "-" +
            (month < 10 ? "0" : "") + std::to_string(month) + "-" +
            (day < 10 ? "0" : "") + std::to_string(day);

        // Добавление операции в вектор
        operations.emplace_back(
            names[name_dist(gen)],           // Случайное ФИО
            card_number,                     // Номер карты
            date,                            // Случайная дата
            operation_types[op_dist(gen)],   // Случайный тип операции
            static_cast<double>(amount_dist(gen))  // Случайная сумма
        );
    }
}

// Однопоточный подсчет суммы операций
double BankDataProcessor::calculateSumSingleThread(const std::string& operation_type,
    const std::string& start_date,
    const std::string& end_date) const {
    double total = 0.0;

    // Проход по всем операциям
    for (const auto& op : operations) {
        // Проверка типа операции и даты
        if (op.operation_type == operation_type &&
            isDateInRange(op.date, start_date, end_date)) {
            total += op.amount;  // Добавление суммы
        }
    }

    return total;
}

// Многопоточный подсчет суммы операций
double BankDataProcessor::calculateSumMultiThread(const std::string& operation_type,
    const std::string& start_date,
    const std::string& end_date,
    int thread_count) const {
    double total = 0.0;                     // Общая сумма
    std::mutex total_mutex;                 // Мьютекс для защиты общей суммы
    std::vector<std::thread> threads;       // Вектор потоков

    // Явное приведение типов для избежания предупреждений
    size_t num_threads = static_cast<size_t>(thread_count);
    size_t chunk_size = operations.size() / num_threads;  // Размер части данных на поток

    // Рабочая функция для каждого потока
    auto worker = [&](size_t start_idx, size_t end_idx) {
        double local_total = 0.0;  // Локальная сумма для этого потока

        // Обработка своей части данных
        for (size_t i = start_idx; i < end_idx && i < operations.size(); ++i) {
            const auto& op = operations[i];
            if (op.operation_type == operation_type &&
                isDateInRange(op.date, start_date, end_date)) {
                local_total += op.amount;
            }
        }

        // Безопасное добавление локальной суммы к общей
        std::lock_guard<std::mutex> lock(total_mutex);
        total += local_total;
        };

    // Создание и запуск потоков
    for (size_t i = 0; i < num_threads; ++i) {
        // Определение диапазона данных для потока
        size_t start_idx = i * chunk_size;
        size_t end_idx = (i == num_threads - 1) ? operations.size() : (i + 1) * chunk_size;
        threads.emplace_back(worker, start_idx, end_idx);
    }

    // Ожидание завершения всех потоков
    for (auto& t : threads) {
        t.join();
    }

    return total;
}

// Вывод всех операций в удобном табличном формате
void BankDataProcessor::printAllOperations() const {
    std::cout << "\n=== All Bank Operations ===\n";
    std::cout << std::left << std::setw(30) << "Card Holder"
        << std::setw(20) << "Card Number"
        << std::setw(12) << "Date"
        << std::setw(15) << "Operation"
        << std::setw(10) << "Amount" << std::endl;
    std::cout << std::string(87, '-') << std::endl;

    for (const auto& op : operations) {
        std::cout << std::left << std::setw(30) << op.card_holder
            << std::setw(20) << op.card_number
            << std::setw(12) << op.date
            << std::setw(15) << op.operation_type
            << std::setw(10) << op.amount << std::endl;
    }
}