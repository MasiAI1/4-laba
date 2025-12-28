#pragma once
#include <iostream>
#include <vector>
#include <string>
#include <chrono>
#include <thread>
#include <mutex>
#include <algorithm>
#include <iomanip>
#include <sstream>
#include <ctime>

// Структура для хранения данных о банковской операции
struct BankOperation {
    std::string card_holder;      // ФИО держателя карты
    std::string card_number;      // Номер карты
    std::string date;            // Дата операции в формате ГГГГ-ММ-ДД
    std::string operation_type;  // Тип операции: deposit, withdrawal, transfer, payment
    double amount;               // Сумма операции

    // Конструктор для удобного создания объектов
    BankOperation(const std::string& holder, const std::string& number,
        const std::string& dt, const std::string& op, double amt)
        : card_holder(holder), card_number(number), date(dt),
        operation_type(op), amount(amt) {
    }
};

// Класс для обработки банковских операций
class BankDataProcessor {
private:
    std::vector<BankOperation> operations;  // Вектор всех операций
    mutable std::mutex mtx;                 // Мьютекс для защиты данных

    // Парсинг даты из строки формата "ГГГГ-ММ-ДД"
    std::tm parseDate(const std::string& date_str) const;

    // Проверка, находится ли дата в указанном диапазоне
    bool isDateInRange(const std::string& date_str,
        const std::string& start_date,
        const std::string& end_date) const;

public:
    // Генерация тестовых данных (для демонстрации)
    void generateTestData(int count);

    // Однопоточная обработка: подсчет суммы операций заданного типа за период
    double calculateSumSingleThread(const std::string& operation_type,
        const std::string& start_date,
        const std::string& end_date) const;

    // Многопоточная обработка: то же самое, но с использованием нескольких потоков
    double calculateSumMultiThread(const std::string& operation_type,
        const std::string& start_date,
        const std::string& end_date,
        int thread_count) const;

    // Вывод всех операций в табличном формате (для отладки)
    void printAllOperations() const;

    // Очистка данных
    void clear() { operations.clear(); }

    // Получение количества операций
    size_t size() const { return operations.size(); }
};