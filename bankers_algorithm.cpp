// bankers_algorithm.cpp
#include "bankers_algorithm.hpp"
#include <iomanip>
#include <chrono>
#include <random>

BankersAlgorithm::BankersAlgorithm(int num_processes, int num_resources,
                                 const std::vector<int>& initial_available)
    : n_processes(num_processes), n_resources(num_resources),
      available(initial_available) {
    processes.reserve(num_processes);
}

void BankersAlgorithm::addProcess(int id, const std::string& name,
                                const std::vector<int>& allocated,
                                const std::vector<int>& max) {
    if (allocated.size() != n_resources || max.size() != n_resources) {
        throw std::invalid_argument("Invalid resource vector size");
    }
    
    processes.emplace_back(id, name, allocated, max);
}

bool BankersAlgorithm::canGrantRequest(int process_id, 
                                     const std::vector<int>& request) {
    const auto& process = processes[process_id];
    
    // 1. Проверка: запрос ≤ потребности
    for (int i = 0; i < n_resources; ++i) {
        if (request[i] > process.need[i]) {
            std::cout << "Process " << process_id 
                     << ": Request exceeds need" << std::endl;
            return false;
        }
    }
    
    // 2. Проверка: запрос ≤ доступных ресурсов
    for (int i = 0; i < n_resources; ++i) {
        if (request[i] > available[i]) {
            std::cout << "Process " << process_id 
                     << ": Not enough resources available" << std::endl;
            return false;
        }
    }
    
    return true;
}

int BankersAlgorithm::findProcessToExecute(const std::vector<int>& work,
                                         const std::vector<bool>& finish) {
    for (int i = 0; i < n_processes; ++i) {
        if (!finish[i]) {
            bool can_execute = true;
            for (int j = 0; j < n_resources; ++j) {
                if (processes[i].need[j] > work[j]) {
                    can_execute = false;
                    break;
                }
            }
            if (can_execute) {
                return i;
            }
        }
    }
    return -1;
}

bool BankersAlgorithm::isSystemSafe(const std::vector<int>& work,
                                  std::vector<bool>& finish) {
    // Копируем доступные ресурсы
    std::vector<int> current_work = work;
    
    // Ищем процесс, который можно выполнить
    int process_to_execute = findProcessToExecute(current_work, finish);
    
    while (process_to_execute != -1) {
        // "Выполняем" процесс - освобождаем его ресурсы
        for (int i = 0; i < n_resources; ++i) {
            current_work[i] += processes[process_to_execute].allocated[i];
        }
        finish[process_to_execute] = true;
        
        // Ищем следующий процесс
        process_to_execute = findProcessToExecute(current_work, finish);
    }
    
    // Проверяем, все ли процессы выполнены
    for (bool f : finish) {
        if (!f) return false;
    }
    return true;
}

bool BankersAlgorithm::requestResources(int process_id, 
                                      const std::vector<int>& request) {
    std::unique_lock<std::mutex> lock(mtx);
    
    if (process_id < 0 || process_id >= n_processes) {
        std::cout << "Invalid process ID" << std::endl;
        return false;
    }
    
    auto& process = processes[process_id];
    
    if (process.finished) {
        std::cout << "Process " << process_id << " is already finished" << std::endl;
        return false;
    }
    
    std::cout << "\nProcess " << process_id << " requesting resources: ";
    for (int r : request) std::cout << r << " ";
    std::cout << std::endl;
    
    // Проверяем возможность выдачи ресурсов
    if (!canGrantRequest(process_id, request)) {
        std::cout << "Request denied: conditions not met" << std::endl;
        return false;
    }
    
    // Пробуем выделить ресурсы (временно)
    std::vector<int> temp_available = available;
    std::vector<int> temp_allocated = process.allocated;
    std::vector<int> temp_need = process.need;
    
    for (int i = 0; i < n_resources; ++i) {
        temp_available[i] -= request[i];
        temp_allocated[i] += request[i];
        temp_need[i] -= request[i];
    }
    
    // Проверяем, останется ли система в безопасном состоянии
    std::vector<bool> temp_finish(n_processes, false);
    
    // Если процесс получит все необходимые ресурсы, он может завершиться
    bool process_can_finish = true;
    for (int i = 0; i < n_resources; ++i) {
        if (temp_need[i] > 0) {
            process_can_finish = false;
            break;
        }
    }
    
    if (process_can_finish) {
        temp_finish[process_id] = true;
        for (int i = 0; i < n_resources; ++i) {
            temp_available[i] += temp_allocated[i];
        }
    }
    
    // Проверяем безопасность
    if (isSystemSafe(temp_available, temp_finish)) {
        // Выделяем ресурсы
        for (int i = 0; i < n_resources; ++i) {
            available[i] -= request[i];
            process.allocated[i] += request[i];
            process.need[i] -= request[i];
        }
        
        std::cout << "Request granted to process " << process_id << std::endl;
        
        // Проверяем, завершен ли процесс
        bool is_finished = true;
        for (int i = 0; i < n_resources; ++i) {
            if (process.need[i] > 0) {
                is_finished = false;
                break;
            }
        }
        
        if (is_finished) {
            process.finished = true;
            std::cout << "Process " << process_id << " has finished execution" << std::endl;
            // Освобождаем ресурсы завершенного процесса
            releaseResources(process_id, process.allocated);
        }
        
        return true;
    } else {
        std::cout << "Request denied: system would be in unsafe state" << std::endl;
        return false;
    }
}

void BankersAlgorithm::releaseResources(int process_id, 
                                      const std::vector<int>& release) {
    std::unique_lock<std::mutex> lock(mtx);
    
    if (process_id < 0 || process_id >= n_processes) {
        std::cout << "Invalid process ID" << std::endl;
        return;
    }
    
    std::cout << "Process " << process_id << " releasing resources: ";
    for (int r : release) std::cout << r << " ";
    std::cout << std::endl;
    
    for (int i = 0; i < n_resources; ++i) {
        available[i] += release[i];
        processes[process_id].allocated[i] -= release[i];
        if (processes[process_id].allocated[i] < 0) {
            processes[process_id].allocated[i] = 0;
        }
    }
}

bool BankersAlgorithm::checkSafety() {
    std::unique_lock<std::mutex> lock(mtx);
    
    std::vector<bool> finish(n_processes, false);
    std::vector<int> work = available;
    
    std::cout << "\n=== Safety Algorithm Execution ===" << std::endl;
    std::cout << "Available resources: ";
    for (int r : work) std::cout << r << " ";
    std::cout << std::endl;
    
    bool safe = isSystemSafe(work, finish);
    
    if (safe) {
        std::cout << "System is in a SAFE state" << std::endl;
        
        // Выводим безопасную последовательность
        std::cout << "Safe sequence: ";
        std::vector<bool> visited(n_processes, false);
        std::vector<int> safe_sequence;
        std::vector<int> current_work = available;
        
        for (int count = 0; count < n_processes; ++count) {
            for (int i = 0; i < n_processes; ++i) {
                if (!visited[i] && !processes[i].finished) {
                    bool can_execute = true;
                    for (int j = 0; j < n_resources; ++j) {
                        if (processes[i].need[j] > current_work[j]) {
                            can_execute = false;
                            break;
                        }
                    }
                    if (can_execute) {
                        safe_sequence.push_back(i);
                        visited[i] = true;
                        for (int j = 0; j < n_resources; ++j) {
                            current_work[j] += processes[i].allocated[j];
                        }
                        break;
                    }
                }
            }
        }
        
        for (size_t i = 0; i < safe_sequence.size(); ++i) {
            std::cout << "P" << safe_sequence[i];
            if (i != safe_sequence.size() - 1) std::cout << " -> ";
        }
        std::cout << std::endl;
    } else {
        std::cout << "System is in an UNSAFE state" << std::endl;
    }
    
    return safe;
}

void BankersAlgorithm::printSystemState() const {
    std::cout << "\n=== Current System State ===" << std::endl;
    
    // Выводим доступные ресурсы
    std::cout << "Available resources: ";
    for (int r : available) std::cout << r << " ";
    std::cout << std::endl;
    
    // Выводим заголовок таблицы
    std::cout << "\nProcess |   Allocated   |     Max     |     Need     | Finished" << std::endl;
    std::cout << "--------|---------------|-------------|--------------|----------" << std::endl;
    
    // Выводим информацию по каждому процессу
    for (const auto& process : processes) {
        std::cout << "  P" << std::setw(2) << process.id << "  | ";
        
        // Выделенные ресурсы
        for (int r : process.allocated) std::cout << std::setw(2) << r << " ";
        std::cout << " | ";
        
        // Максимальные потребности
        for (int r : process.max) std::cout << std::setw(2) << r << " ";
        std::cout << " | ";
        
        // Потребности
        for (int r : process.need) std::cout << std::setw(2) << r << " ";
        std::cout << " | ";
        
        // Статус завершения
        std::cout << (process.finished ? "  Yes  " : "  No   ") << std::endl;
    }
}

void BankersAlgorithm::simulateProcesses(int iterations) {
    std::cout << "\n=== Process Simulation ===" << std::endl;
    
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> process_dist(0, n_processes - 1);
    std::uniform_int_distribution<> resource_dist(1, 3);
    std::uniform_int_distribution<> action_dist(0, 1); // 0=request, 1=release
    
    for (int i = 0; i < iterations; ++i) {
        std::cout << "\n--- Iteration " << i + 1 << " ---" << std::endl;
        
        int process_id = process_dist(gen);
        
        if (processes[process_id].finished) {
            std::cout << "Process " << process_id << " is already finished" << std::endl;
            continue;
        }
        
        if (action_dist(gen) == 0) {
            // Запрос ресурсов
            std::vector<int> request(n_resources);
            for (int j = 0; j < n_resources; ++j) {
                request[j] = resource_dist(gen);
            }
            requestResources(process_id, request);
        } else {
            // Освобождение ресурсов
            std::vector<int> release(n_resources);
            for (int j = 0; j < n_resources; ++j) {
                release[j] = std::min(resource_dist(gen), 
                                     processes[process_id].allocated[j]);
            }
            releaseResources(process_id, release);
        }
        
        printSystemState();
        checkSafety();
        
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
}

void BankersAlgorithm::demonstrateAlgorithm() {
    std::cout << "\n=== Banker's Algorithm Demonstration ===" << std::endl;
    
    // Инициализируем систему
    std::cout << "Initializing system with:" << std::endl;
    std::cout << "- " << n_processes << " processes" << std::endl;
    std::cout << "- " << n_resources << " resource types" << std::endl;
    
    printSystemState();
    
    // Проверяем начальное состояние
    checkSafety();
    
    // Демонстрируем несколько операций
    std::cout << "\n=== Performing Example Operations ===" << std::endl;
    
    // Пример 1: Процесс 0 запрашивает ресурсы
    std::vector<int> request1 = {1, 0, 2};
    std::cout << "\nExample 1: Process 0 requests resources [1, 0, 2]" << std::endl;
    requestResources(0, request1);
    printSystemState();
    checkSafety();
    
    // Пример 2: Процесс 1 запрашивает ресурсы
    std::vector<int> request2 = {3, 3, 0};
    std::cout << "\nExample 2: Process 1 requests resources [3, 3, 0]" << std::endl;
    requestResources(1, request2);
    printSystemState();
    checkSafety();
    
    // Пример 3: Процесс 0 освобождает ресурсы
    std::vector<int> release1 = {0, 0, 2};
    std::cout << "\nExample 3: Process 0 releases resources [0, 0, 2]" << std::endl;
    releaseResources(0, release1);
    printSystemState();
    checkSafety();
    
    std::cout << "\n=== Demonstration Complete ===" << std::endl;
}

void demonstrateBankersAlgorithm() {
    std::cout << "\n=== Banker's Algorithm Implementation ===" << std::endl;
    std::cout << "Preventing deadlocks in resource allocation" << std::endl;
    
    // Пример из классического описания алгоритма банкира
    int num_processes = 5;
    int num_resources = 3;
    
    // Доступные ресурсы системы
    std::vector<int> available = {3, 3, 2};
    
    // Создаем алгоритм банкира
    BankersAlgorithm banker(num_processes, num_resources, available);
    
    // Добавляем процессы с их выделенными и максимальными потребностями
    // Примерные данные для 5 процессов и 3 ресурсов
    banker.addProcess(0, "P0", {0, 1, 0}, {7, 5, 3});
    banker.addProcess(1, "P1", {2, 0, 0}, {3, 2, 2});
    banker.addProcess(2, "P2", {3, 0, 2}, {9, 0, 2});
    banker.addProcess(3, "P3", {2, 1, 1}, {2, 2, 2});
    banker.addProcess(4, "P4", {0, 0, 2}, {4, 3, 3});
    
    // Меню для демонстрации
    int choice;
    do {
        std::cout << "\n=== Banker's Algorithm Menu ===" << std::endl;
        std::cout << "1. Show current system state" << std::endl;
        std::cout << "2. Check system safety" << std::endl;
        std::cout << "3. Run demonstration" << std::endl;
        std::cout << "4. Simulate process execution" << std::endl;
        std::cout << "5. Manual resource request" << std::endl;
        std::cout << "6. Manual resource release" << std::endl;
        std::cout << "7. Return to main menu" << std::endl;
        std::cout << "Choice: ";
        std::cin >> choice;
        
        switch (choice) {
            case 1:
                banker.printSystemState();
                break;
            case 2:
                banker.checkSafety();
                break;
            case 3:
                banker.demonstrateAlgorithm();
                break;
            case 4:
                banker.simulateProcesses(10);
                break;
            case 5: {
                int pid;
                std::cout << "Enter process ID (0-4): ";
                std::cin >> pid;
                std::vector<int> request(num_resources);
                std::cout << "Enter request for " << num_resources << " resources: ";
                for (int i = 0; i < num_resources; ++i) {
                    std::cin >> request[i];
                }
                banker.requestResources(pid, request);
                break;
            }
            case 6: {
                int pid;
                std::cout << "Enter process ID (0-4): ";
                std::cin >> pid;
                std::vector<int> release(num_resources);
                std::cout << "Enter release for " << num_resources << " resources: ";
                for (int i = 0; i < num_resources; ++i) {
                    std::cin >> release[i];
                }
                banker.releaseResources(pid, release);
                break;
            }
            case 7:
                std::cout << "Returning to main menu..." << std::endl;
                break;
            default:
                std::cout << "Invalid choice. Try again." << std::endl;
        }
    } while (choice != 7);
}