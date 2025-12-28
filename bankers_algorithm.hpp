// bankers_algorithm.hpp
#pragma once

#include <vector>
#include <string>
#include <iostream>
#include <algorithm>
#include <thread>
#include <mutex>
#include <condition_variable>

// Структура для представления состояния процесса
struct ProcessState {
    int id;
    std::string name;
    std::vector<int> allocated;   // Уже выделенные ресурсы
    std::vector<int> max;         // Максимальные потребности
    std::vector<int> need;        // Оставшиеся потребности (max - allocated)
    bool finished;
    
    ProcessState(int pid, const std::string& pname, 
                 const std::vector<int>& alloc, 
                 const std::vector<int>& max_res)
        : id(pid), name(pname), allocated(alloc), 
          max(max_res), finished(false) {
        // Вычисляем потребности
        need.resize(alloc.size());
        for (size_t i = 0; i < alloc.size(); ++i) {
            need[i] = max[i] - allocated[i];
        }
    }
};

// Класс для реализации алгоритма банкира
class BankersAlgorithm {
private:
    int n_processes;              // Количество процессов
    int n_resources;              // Количество типов ресурсов
    std::vector<int> available;   // Доступные ресурсы
    std::vector<ProcessState> processes;  // Состояния процессов
    std::mutex mtx;               // Мьютекс для потокобезопасности
    std::condition_variable cv;   // Условная переменная для ожидания
    
    // Проверяет, можно ли удовлетворить запрос
    bool canGrantRequest(int process_id, const std::vector<int>& request);
    
    // Проверяет систему на безопасность
    bool isSystemSafe(const std::vector<int>& work, 
                      std::vector<bool>& finish);
    
    // Находит процесс, который можно выполнить
    int findProcessToExecute(const std::vector<int>& work, 
                            const std::vector<bool>& finish);

public:
    // Конструктор
    BankersAlgorithm(int num_processes, int num_resources, 
                    const std::vector<int>& initial_available);
    
    // Добавление процесса
    void addProcess(int id, const std::string& name,
                   const std::vector<int>& allocated,
                   const std::vector<int>& max);
    
    // Запрос ресурсов процессом (возвращает true, если запрос удовлетворен)
    bool requestResources(int process_id, const std::vector<int>& request);
    
    // Освобождение ресурсов процессом
    void releaseResources(int process_id, const std::vector<int>& release);
    
    // Проверка, находится ли система в безопасном состоянии
    bool checkSafety();
    
    // Вывод текущего состояния системы
    void printSystemState() const;
    
    // Симуляция работы процессов (для демонстрации)
    void simulateProcesses(int iterations);
    
    // Демонстрация работы алгоритма
    void demonstrateAlgorithm();
};

// Функция для демонстрации алгоритма банкира
void demonstrateBankersAlgorithm();