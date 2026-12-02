
#include "STUDENT.h"
#include "StudentList.h"
#include "TextSearch.h"

#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>


#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#endif


namespace {
    std::string readLine(const std::string& prompt) {
        std::cout << prompt;
        std::string line;
        if (!std::getline(std::cin >> std::ws, line)) {
            throw std::runtime_error("Ввод прерван или достигнут конец потока.");
        }
        return line;
    }

    int readInteger(const std::string& prompt) {
        const std::string line = readLine(prompt);
        std::istringstream parser(line);
        int value = 0;
        std::string extra;
        if (!(parser >> value) || parser >> extra) {
            throw std::invalid_argument("Ожидается одно целое число в допустимом диапазоне int.");
        }
        return value;
    }

    std::size_t readPosition(const std::string& prompt,
        std::size_t minimum, std::size_t maximum) {
        if (minimum > maximum) {
            throw std::logic_error("Внутренняя ошибка: неверные границы позиций.");
        }
        const std::string line = readLine(prompt);
        if (line.find('-') != std::string::npos) {
            throw std::invalid_argument("Позиция не может быть отрицательной.");
        }
        std::istringstream parser(line);
        unsigned long long raw = 0;
        std::string extra;
        if (!(parser >> raw) || parser >> extra ||
            raw > static_cast<unsigned long long>(
                std::numeric_limits<std::size_t>::max())) {
            throw std::invalid_argument("Неверный формат или размер позиции.");
        }
        const std::size_t value = static_cast<std::size_t>(raw);
        if (value < minimum || value > maximum) {
            std::ostringstream message;
            message << "Позиция должна быть от " << minimum << " до " << maximum << ".";
            throw std::out_of_range(message.str());
        }
        return value;
    }

    // Считывание нового динамического массива и замена всех оценок студента.
    void replaceGrades(STUDENT& student) {
        const std::size_t count = readPosition("Новое количество оценок: ", 1,
            static_cast<std::size_t>(
                std::numeric_limits<int>::max()));
        int* grades = new int[count];
        try {
            for (std::size_t i = 0; i < count; ++i) {
                std::ostringstream prompt;
                prompt << "Оценка №" << i + 1 << " (1–5): ";
                grades[i] = readInteger(prompt.str());
            }
            student.setGrades(grades, count);
        }
        catch (...) {
            delete[] grades;
            throw;
        }
        delete[] grades;
    }

    void addStudent(StudentList& list) {
        const std::size_t position = readPosition(
            "Позиция вставки (от 1 до N+1): ", 1, list.getSize() + 1);
        STUDENT student; // конструктор без параметров
        if (!(std::cin >> student)) { // перегруженный оператор извлечения >>
            throw std::runtime_error("Некорректный ввод данных студента.");
        }
        list.insertAt(position - 1, student); // внутри выполняется копирование
        std::cout << "Студент добавлен. После вставки список отсортирован "
            "по возрастанию среднего балла.\n";
    }

    void editStudent(StudentList& list) {
        if (list.getSize() == 0) {
            std::cout << "Нечего редактировать: список пуст.\n";
            return;
        }
        list.printAll(std::cout);
        const std::size_t position = readPosition(
            "Номер студента для редактирования: ", 1, list.getSize());
        STUDENT& student = list.getAt(position - 1);
        std::cout << "1 — Фамилия\n"
            "2 — Инициалы\n"
            "3 — Номер группы\n"
            "4 — Одна оценка\n"
            "5 — Все оценки и их количество\n"
            "6 — Фамилия и инициалы вместе\n"
            "7 — Вся запись студента\n";
        const int choice = readInteger("Что изменить? ");
        switch (choice) {
        case 1:
            student.setSurname(readLine("Новая фамилия: "));
            break;
        case 2:
            student.setInitials(readLine("Новые инициалы: "));
            break;
        case 3:
            student.setGroup(readInteger("Новый номер группы: "));
            break;
        case 4: {
            const std::size_t gradeIndex = readPosition(
                "Номер оценки: ", 1, student.getGradeCount());
            student.setGrade(gradeIndex - 1, readInteger("Новая оценка (1–5): "));
            break;
        }
        case 5:
            replaceGrades(student);
            break;
        case 6: {
            const std::string surname = readLine("Новая фамилия: ");
            const std::string initials = readLine("Новые инициалы: ");
            student.setName(surname, initials);
            break;
        }
        case 7: {
            STUDENT replacement;
            if (!(std::cin >> replacement)) {
                throw std::runtime_error("Неверный формат записи студента.");
            }
            list.setAt(position - 1, replacement); // оператор присваивания
            break;
        }
        default:
            throw std::invalid_argument("Пункт редактирования не существует.");
        }
        list.sortByAverage(); // изменения оценок могли изменить место студента
        std::cout << "Запись обновлена. Сортировка восстановлена.\n";
    }

    void deleteStudent(StudentList& list) {
        if (list.getSize() == 0) {
            std::cout << "Нечего удалять: список пуст.\n";
            return;
        }
        list.printAll(std::cout);
        const std::size_t position = readPosition(
            "Порядковый номер удаляемого студента: ", 1, list.getSize());
        list.eraseAt(position - 1);
        std::cout << "Студент удалён, память освобождена.\n";
    }

    void searchFile() {
        const std::string filePath = readLine("Путь к UTF-8 файлу: ");
        const std::string word = readLine("Одно слово для поиска: ");
        std::cout << "Предложения, содержащие слово «" << word << "»:\n";
        const std::size_t count = TextSearch::printSentencesWithWord(
            filePath, word, std::cout);
        std::cout << "Найдено предложений: " << count << ".\n";
    }

    void demonstrateCopy(const StudentList& original) {
        const std::size_t capacity = readPosition(
            "Начальная вместимость дополнительного списка (0 и больше): ",
            0, static_cast<std::size_t>(std::numeric_limits<int>::max()));
        StudentList reserved(capacity);    // конструктор с параметром
        reserved = original;             // перегруженное присваивание
        StudentList copy(original);       // конструктор копирования
        std::cout << "Результат независимого копирования списка:\n";
        copy.printAll(std::cout);
        std::cout << "Второй экземпляр также содержит " << reserved.getSize()
            << " записей. После выхода из этого пункта обе копии удалятся.\n";
    }

    void printMenu() {
        std::cout << "\n========== ЛР №2 — ВАРИАНТ 2 ==========\n"
            "1. Добавить студента на выбранную позицию\n"
            "2. Просмотреть всех студентов (по среднему баллу)\n"
            "3. Редактировать любую запись студента\n"
            "4. Удалить студента\n"
            "5. Показать студентов с оценками только 4 и 5\n"
            "6. Поиск предложений с заданным словом в файле\n"
            "7. Продемонстрировать копирование списка\n"
            "8. Удалить все записи\n"
            "0. Завершить программу\n";
    }
}

int main() {
#ifdef _WIN32
    // Чтобы русские сообщения и имена читались в консоли Windows.
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    StudentList students; // без начальных, заранее заданных записей
    while (true) {
        printMenu();
        try {
            const int choice = readInteger("Ваш выбор: ");
            switch (choice) {
            case 0:
                std::cout << "Завершение программы.\n";
                return 0;
            case 1:
                addStudent(students);
                break;
            case 2:
                students.printAll(std::cout);
                break;
            case 3:
                editStudent(students);
                break;
            case 4:
                deleteStudent(students);
                break;
            case 5:
                students.printExcellent(std::cout);
                break;
            case 6:
                searchFile();
                break;
            case 7:
                demonstrateCopy(students);
                break;
            case 8:
                students.clear();
                std::cout << "Список очищен.\n";
                break;
            default:
                std::cout << "В меню нет такого пункта.\n";
            }
        }
        catch (const std::exception& error) {
            // Любое пользовательское исключение всегда получает пояснение.
            std::cerr << "[Исключение] " << error.what() << '\n';
            if (std::cin.eof()) {
                std::cout << "Ввод завершился — выходим.\n";
                break;
            }
            if (std::cin.fail()) {
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            }
        }
    }
    return 0;
}
