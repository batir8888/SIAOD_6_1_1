#include <iostream>
#include <fstream>
#include <cstring>
#include <chrono>
#include <vector>
#include <iomanip>
#include <random>
#include <set>

using namespace std;

struct Product {
    int article;        // ключ - 6-значный номер (100000-999999)
    char name[50];      // наименование товара
    char unit[20];      // единица измерения
    float price;        // цена
    char description[50]; // описание
};

// Заполнение бинарного файла случайными записями
void createProductFile(const string& filename, int n) {
    ofstream file(filename, ios::binary);
    if (!file) {
        cerr << "Ошибка открытия файла!" << endl;
        return;
    }

    mt19937 gen(random_device{}());
    uniform_int_distribution<> dis(100000, 999999);
    uniform_real_distribution<> price_dis(10.0, 10000.0);

    set<int> usedArticles;

    const char* units[] = {"шт", "кг", "л", "м", "уп", "пак"};
    const char* names[] = {"Товар", "Продукт", "Изделие", "Предмет", "Вещество", "Материал"};
    const char* descriptions[] = {"Хорошее", "Отличное", "Премиум", "Стандарт", "Экономный", "Люкс"};

    for (int i = 0; i < n; i++) {
        Product prod;

        // Генерируем уникальный артикул
        do {
            prod.article = dis(gen);
        } while (usedArticles.count(prod.article));
        usedArticles.insert(prod.article);

        // Заполняем остальные поля
        sprintf(prod.name, "%s_%d", names[i % 6], prod.article);
        strcpy(prod.unit, units[i % 6]);
        prod.price = price_dis(gen);
        sprintf(prod.description, "%s_%d", descriptions[i % 6], i);

        file.write((char*)&prod, sizeof(Product));
    }

    file.close();
    cout << "Файл создан: " << filename << " (" << n << " записей)" << endl;
}

// Линейный поиск БЕЗ барьера
Product linearSearchWithoutBarrier(const string& filename, int searchKey, long& comparisons, long& duration) {
    ifstream file(filename, ios::binary);
    Product prod, result = {-1, "", "", 0, ""};
    comparisons = 0;

    if (!file) {
        cerr << "Ошибка открытия файла!" << endl;
        return result;
    }

    // Загружаем файл в буфер (вне замера времени)
    vector<Product> buffer;
    while (file.read((char*)&prod, sizeof(Product))) {
        buffer.push_back(prod);
    }
    file.close();

    // Измеряем только поиск
    auto start = chrono::high_resolution_clock::now();

    for (size_t i = 0; i < buffer.size(); i++) {
        comparisons++;
        if (buffer[i].article == searchKey) {
            result = buffer[i];
            break;
        }
    }

    auto end = chrono::high_resolution_clock::now();
    duration = chrono::duration_cast<chrono::nanoseconds>(end - start).count();

    return result;
}

// Линейный поиск С барьером
Product linearSearchWithBarrier(const string& filename, int searchKey, long& comparisons, long& duration) {
    ifstream file(filename, ios::binary);
    Product prod, result = {-1, "", "", 0, ""};
    comparisons = 0;

    if (!file) {
        cerr << "Ошибка открытия файла!" << endl;
        return result;
    }

    // Читаем все записи в буфер
    vector<Product> buffer;
    while (file.read((char*)&prod, sizeof(Product))) {
        buffer.push_back(prod);
    }
    file.close();

    auto start = chrono::high_resolution_clock::now();
    // Добавляем барьер
    Product barrier;
    barrier.article = searchKey;
    buffer.push_back(barrier);

    // Поиск с барьером
    int i = 0;
    while (buffer[i].article != searchKey) {
        comparisons++;
        i++;
    }

    comparisons++; // Последнее сравнение

    // Если нашли барьер, не найдено; если раньше - найдено
    if (i < buffer.size() - 1) {
        result = buffer[i];
    }

    auto end = chrono::high_resolution_clock::now();
    duration = chrono::duration_cast<chrono::nanoseconds>(end - start).count();

    return result;
}

int main() {
    cout << "\n";
    cout << "╔══════════════════════════════════════════════════════════════════════════════════════════╗\n";
    cout << "║              ЗАДАНИЕ 1: ЛИНЕЙНЫЙ ПОИСК С БАРЬЕРОМ И БЕЗ БАРЬЕРА                       ║\n";
    cout << "║                    (Худший случай - поиск последнего элемента)                          ║\n";
    cout << "╚══════════════════════════════════════════════════════════════════════════════════════════╝\n\n";

    vector<int> sizes = {100, 1000, 10000};

    cout << "┌──────────┬──────────────────────────────────┬──────────────────────────────────┐\n";
    cout << "│  Размер  │     БЕЗ БАРЬЕРА                  │      С БАРЬЕРОМ                  │\n";
    cout << "│   n      │  Время (нс) │ Сравнений (n)     │  Время (нс) │ Сравнений (n)     │\n";
    cout << "├──────────┼─────────────┼───────────────────┼─────────────┼───────────────────┤\n";

    for (int n : sizes) {
        string filename = "products_" + to_string(n) + ".bin";

        // Создаем файл
        createProductFile(filename, n);

        // Получаем последний артикул для худшего случая
        ifstream file(filename, ios::binary);
        Product lastProd;
        Product prod;
        while (file.read((char*)&prod, sizeof(Product))) {
            lastProd = prod;
        }
        file.close();
        int keyToFind = lastProd.article;

        // БЕЗ барьера
        long comp1 = 0, dur1 = 0;
        linearSearchWithoutBarrier(filename, keyToFind, comp1, dur1);

        // С барьером
        long comp2 = 0, dur2 = 0;
        linearSearchWithBarrier(filename, keyToFind, comp2, dur2);

        cout << "│" << setw(8) << n << " │";
        cout << setw(13) << dur1 << " │";
        cout << setw(19) << comp1 << " │";
        cout << setw(13) << dur2 << " │";
        cout << setw(19) << comp2 << " │\n";

        remove(filename.c_str());
    }

    cout << "└──────────┴─────────────┴───────────────────┴─────────────┴───────────────────┘\n\n";

    cout << "╔══════════════════════════════════════════════════════════════════════════════════════════╗\n";
    cout << "║                              АНАЛИЗ РЕЗУЛЬТАТОВ                                         ║\n";
    cout << "╠══════════════════════════════════════════════════════════════════════════════════════════╣\n";
    cout << "║ • Алгоритм: Линейный поиск (метод грубой силы)                                         ║\n";
    cout << "║ • Теоретическая сложность: O(n) в худшем случае                                        ║\n";
    cout << "║ • Худший случай: поиск последнего элемента или отсутствующего элемента                ║\n";
    cout << "║ • Количество сравнений: равно количеству проверенных элементов                         ║\n";
    cout << "║ • Барьер: исключает проверку условия выхода из цикла (экономит ~10-15% операций)      ║\n";
    cout << "║ • Данные: Товары с уникальными 6-значными артикулами (100000-999999)                   ║\n";
    cout << "╚══════════════════════════════════════════════════════════════════════════════════════════╝\n\n";

    return 0;
}