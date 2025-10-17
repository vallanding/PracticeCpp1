#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <unordered_map>
#include <memory>
#include <stdexcept>
#include <iomanip>

// Базовый класс для исключений команд
class CommandException : public std::exception {
private:
    std::string message_;
    std::string usage_;

public:
    CommandException(const std::string& message, const std::string& usage = "")
        : message_(message), usage_(usage) {
    }

    const char* what() const noexcept override {
        return message_.c_str();
    }

    const std::string& getUsage() const { return usage_; }
};

// Модели данных
struct Meal {
    int id;
    std::string name;
    double price;
};

struct OrderItem {
    int meal_id;
    int quantity;
};

class Order {
private:
    static int next_id;
    int id_;
    std::vector<OrderItem> items_;

public:
    Order() : id_(++next_id) {}

    int getId() const { return id_; }

    void addItem(int meal_id, int quantity) {
        items_.push_back({ meal_id, quantity });
    }

    const std::vector<OrderItem>& getItems() const { return items_; }
};

int Order::next_id = 0;

// Основной класс системы
class CanteenSystem {
private:
    std::unordered_map<int, Meal> menu_;
    std::unordered_map<int, std::unique_ptr<Order>> orders_;

    void initializeMenu() {
        menu_ = {
            {1, {1, "Борщ", 150.0}},
            {2, {2, "Котлета с пюре", 200.0}},
            {3, {3, "Салат Цезарь", 180.0}},
            {4, {4, "Пицца Маргарита", 350.0}},
            {5, {5, "Компот", 60.0}}
        };
    }

    int parseId(const std::string& str, const std::string& field) {
        try {
            return std::stoi(str);
        }
        catch (const std::exception&) {
            throw CommandException("Неверный формат " + field + ": " + str);
        }
    }

    void validateMealId(int meal_id) {
        if (menu_.find(meal_id) == menu_.end()) {
            throw CommandException("Блюдо с ID " + std::to_string(meal_id) + " не найдено");
        }
    }

    void validateOrderId(int order_id) {
        if (orders_.find(order_id) == orders_.end()) {
            throw CommandException("Заказ с ID " + std::to_string(order_id) + " не найден");
        }
    }

    void validateQuantity(int quantity) {
        if (quantity <= 0) {
            throw CommandException("Количество должно быть положительным числом");
        }
    }

public:
    CanteenSystem() {
        initializeMenu();
    }

    void executeCommand(const std::vector<std::string>& tokens) {
        if (tokens.empty()) return;

        const std::string& command = tokens[0];

        try {
            if (command == "menu" && tokens.size() >= 2 && tokens[1] == "show") {
                if (tokens.size() != 2) {
                    throw CommandException("Неверное количество аргументов", "menu show");
                }
                menuShow();
            }
            else if (command == "order" && tokens.size() >= 2) {
                if (tokens[1] == "new") {
                    if (tokens.size() != 2) {
                        throw CommandException("Неверное количество аргументов", "order new");
                    }
                    orderNew();
                }
                else if (tokens.size() >= 4 && tokens[2] == "add") {
                    if (tokens.size() != 5) {
                        throw CommandException("Неверное количество аргументов",
                            "order <order-id> add <meal-id> <quantity>");
                    }
                    int order_id = parseId(tokens[1], "ID заказа");
                    int meal_id = parseId(tokens[3], "ID блюда");
                    int quantity = parseId(tokens[4], "количество");
                    orderAdd(order_id, meal_id, quantity);
                }
                else if (tokens.size() >= 3 && tokens[2] == "show") {
                    if (tokens.size() != 3) {
                        throw CommandException("Неверное количество аргументов",
                            "order <order-id> show");
                    }
                    int order_id = parseId(tokens[1], "ID заказа");
                    orderShow(order_id);
                }
                else {
                    throw CommandException("Неизвестная подкоманда order: " + (tokens.size() > 2 ? tokens[2] : ""));
                }
            }
            else {
                throw CommandException("Неизвестная команда: " + command);
            }
        }
        catch (const CommandException& e) {
            std::cout << "Ошибка: " << e.what() << std::endl;
            if (!e.getUsage().empty()) {
                std::cout << "Использование: " << e.getUsage() << std::endl;
            }
        }
        catch (const std::exception& e) {
            std::cout << "Системная ошибка: " << e.what() << std::endl;
        }
    }

    void menuShow() {
        std::cout << "=== МЕНЮ ===\n";
        std::cout << "ID  Блюдо              Цена\n";
        std::cout << "---------------------------\n";
        for (const auto& [id, meal] : menu_) {
            std::cout << std::setw(2) << meal.id << "  "
                << std::setw(18) << std::left << meal.name
                << std::setw(6) << std::right << meal.price << " руб.\n";
        }
    }

    void orderNew() {
        auto order = std::make_unique<Order>();
        int id = order->getId();
        orders_[id] = std::move(order);
        std::cout << "Создан заказ ID: " << id << std::endl;
    }

    void orderAdd(int order_id, int meal_id, int quantity) {
        validateOrderId(order_id);
        validateMealId(meal_id);
        validateQuantity(quantity);

        orders_[order_id]->addItem(meal_id, quantity);
        std::cout << "Добавлено " << quantity << " x " << menu_[meal_id].name
            << " в заказ " << order_id << std::endl;
    }

    void orderShow(int order_id) {
        validateOrderId(order_id);

        Order* order = orders_[order_id].get();
        std::cout << "=== ЗАКАЗ №" << order_id << " ===\n";

        double total = 0;
        for (const auto& item : order->getItems()) {
            const Meal& meal = menu_[item.meal_id];
            double item_total = item.quantity * meal.price;
            total += item_total;

            std::cout << "- " << meal.name << " (" << item.quantity << " x "
                << meal.price << " руб.) = " << item_total << " руб.\n";
        }

        std::cout << "ИТОГО: " << total << " руб.\n";
    }
};

// Парсер ввода
std::vector<std::string> parseInput(const std::string& input) {
    std::vector<std::string> tokens;
    std::istringstream iss(input);
    std::string token;

    while (iss >> token) {
        tokens.push_back(token);
    }

    return tokens;
}

int main() {
    CanteenSystem system;
    std::string input;
    setlocale(LC_ALL, "Rus");
    std::cout << "Система управления заказами столовой\n";
    std::cout << "Доступные команды:\n";
    std::cout << "  menu show\n";
    std::cout << "  order new\n";
    std::cout << "  order <order-id> add <meal-id> <quantity>\n";
    std::cout << "  order <order-id> show\n";
    std::cout << "  exit\n\n";

    while (true) {
        std::cout << "> ";
        std::getline(std::cin, input);

        if (input == "exit") {
            break;
        }

        auto tokens = parseInput(input);
        system.executeCommand(tokens);
    }

    return 0;
}