#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <algorithm>
#include <limits>

struct Task {
    int id;
    std::string title;
    bool done;
};

class TodoList {
private:
    std::vector<Task> tasks;
    int nextId;

    static const std::string FILE_NAME;

public:
    TodoList() : nextId(1) {
        loadFromFile();
    }

    void addTask(const std::string& title) {
        tasks.push_back({ nextId++, title, false });
        std::cout << "Dodano zadanie.\n";
        saveToFile();
    }

    void showTasks() const {
        if (tasks.empty()) {
            std::cout << "Brak zadan na liscie.\n";
            return;
        }

        std::cout << "\n--- Lista zadan ---\n";
        for (const auto& t : tasks) {
            std::cout << "[" << t.id << "] "
                      << t.title
                      << " | " << (t.done ? "zrobione" : "do zrobienia")
                      << "\n";
        }
        std::cout << "-------------------\n\n";
    }

    void markDone(int id) {
        auto it = findById(id);
        if (it == tasks.end()) {
            std::cout << "Nie znaleziono zadania o ID " << id << ".\n";
            return;
        }
        if (it->done) {
            std::cout << "Zadanie juz jest oznaczone jako zrobione.\n";
            return;
        }
        it->done = true;
        std::cout << "Zadanie oznaczone jako wykonane.\n";
        saveToFile();
    }

    void removeTask(int id) {
        auto it = findById(id);
        if (it == tasks.end()) {
            std::cout << "Nie znaleziono zadania o ID " << id << ".\n";
            return;
        }
        tasks.erase(it);
        std::cout << "Zadanie usuniete.\n";
        saveToFile();
    }

private:
    std::vector<Task>::iterator findById(int id) {
        return std::find_if(tasks.begin(), tasks.end(),
            [id](const Task& t) { return t.id == id; });
    }

    void saveToFile() const {
        std::ofstream file(FILE_NAME);
        if (!file.is_open()) return;

        file << nextId << "\n";
        for (const auto& t : tasks) {
            file << t.id << "\n"
                 << t.title << "\n"
                 << t.done << "\n";
        }
    }

    void loadFromFile() {
        std::ifstream file(FILE_NAME);
        if (!file.is_open()) return;

        file >> nextId;
        file.ignore();

        Task t;
        while (std::getline(file, t.title)) {
            break; 
        }

        
        file.clear();
        file.seekg(0);
        file >> nextId;

        int done;
        while (file >> t.id) {
            file.ignore();
            if (!std::getline(file, t.title)) break;
            if (!(file >> done)) break;
            file.ignore();
            t.done = static_cast<bool>(done);
            tasks.push_back(t);
        }
    }
};

const std::string TodoList::FILE_NAME = "tasks.txt";

int getInt() {
    int val;
    while (!(std::cin >> val)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Podaj liczbe: ";
    }
    std::cin.ignore();
    return val;
}

int main() {
    TodoList list;
    int choice;

    do {
        std::cout << "\n1. Dodaj zadanie\n"
                  << "2. Pokaz zadania\n"
                  << "3. Oznacz jako wykonane\n"
                  << "4. Usun zadanie\n"
                  << "5. Wyjscie\n"
                  << "\nWybierz opcje: ";

        choice = getInt();

        switch (choice) {
            case 1: {
                std::cout << "Tytul zadania: ";
                std::string title;
                std::getline(std::cin, title);
                if (!title.empty())
                    list.addTask(title);
                else
                    std::cout << "Tytul nie moze byc pusty.\n";
                break;
            }
            case 2:
                list.showTasks();
                break;
            case 3: {
                std::cout << "Podaj ID zadania: ";
                list.markDone(getInt());
                break;
            }
            case 4: {
                std::cout << "Podaj ID zadania: ";
                list.removeTask(getInt());
                break;
            }
            case 5:
                std::cout << "Do widzenia!\n";
                break;
            default:
                std::cout << "Nieznana opcja.\n";
        }
    } while (choice != 5);

    return 0;
}