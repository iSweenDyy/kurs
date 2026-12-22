// Курсовая работа: наибольшее паросочетание в двудольном графе.
// main.cpp: консольное меню, ввод/вывод, замеры времени.
// Алгоритмы (matching.cpp) и граф (graph.cpp) ничего не знают о консоли.

#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

#include "graph.h"
#include "matching.h"

using namespace std;

// Данные текущего сеанса работы (только данные, без логики)
struct Session {
    Graph graph;
    bool hasGraph = false;
    MatchingResult result;
    bool hasResult = false;
    string algoName;
};

// Сколько пар / списков смежности выводить на экран, чтобы не засорять консоль
const int MAX_PRINT_PAIRS = 100;
const int MAX_PRINT_VERTICES = 30;
const long long MAX_EDGES_EXPERIMENT = 20000000;

// ---------------------------------------------------------------
// Ввод с проверкой
// ---------------------------------------------------------------

// Читает строку; при конце ввода (Ctrl+D / Ctrl+Z) завершает программу
static string readLine(const string& prompt) {
    cout << prompt;
    string line;
    if (!getline(cin, line)) {
        cout << "\nВвод завершён. Выход из программы.\n";
        exit(0);
    }
    return line;
}

// Читает целое число из диапазона [lo, hi], повторяет запрос при ошибке
static int readInt(const string& prompt, int lo, int hi) {
    while (true) {
        string line = readLine(prompt);
        istringstream iss(line);
        long long x;
        string extra;
        if (!(iss >> x) || (iss >> extra)) {
            cout << "Ошибка: нужно ввести одно целое число.\n";
            continue;
        }
        if (x < lo || x > hi) {
            cout << "Ошибка: число должно быть от " << lo << " до " << hi << ".\n";
            continue;
        }
        return static_cast<int>(x);
    }
}

// Читает два целых числа в одной строке, например "2 3"
static void readTwoInts(const string& prompt, int lo1, int hi1, int lo2, int hi2,
    int& a, int& b) {
    while (true) {
        string line = readLine(prompt);
        istringstream iss(line);
        long long x, y;
        string extra;
        if (!(iss >> x >> y) || (iss >> extra)) {
            cout << "Ошибка: нужно ввести два целых числа через пробел.\n";
            continue;
        }
        if (x < lo1 || x > hi1 || y < lo2 || y > hi2) {
            cout << "Ошибка: левая вершина от " << lo1 << " до " << hi1
                << ", правая от " << lo2 << " до " << hi2 << ".\n";
            continue;
        }
        a = static_cast<int>(x);
        b = static_cast<int>(y);
        return;
    }
}

// ---------------------------------------------------------------
// Вывод
// ---------------------------------------------------------------

// Дополняет строку пробелами справа до width СИМВОЛОВ.
// setw считает байты, а русские буквы в UTF-8 занимают по 2 байта,
// поэтому для текста с кириллицей таблица выравнивается этой функцией.
static string padRight(const string& s, int width) {
    int chars = 0;
    for (size_t i = 0; i < s.size(); ++i)
        if ((static_cast<unsigned char>(s[i]) & 0xC0) != 0x80) ++chars;
    string result = s;
    if (chars < width) result.append(width - chars, ' ');
    return result;
}

static void printMenu() {
    cout << "\n===== Наибольшее паросочетание в двудольном графе =====\n"
        << "1. Загрузить граф из файла\n"
        << "2. Ввести граф вручную\n"
        << "3. Сгенерировать случайный граф\n"
        << "4. Показать текущий граф\n"
        << "5. Найти паросочетание (алгоритм Куна)\n"
        << "6. Найти паросочетание (алгоритм Хопкрофта-Карпа)\n"
        << "7. Сравнить время работы алгоритмов на текущем графе\n"
        << "8. Серия экспериментов на случайных графах\n"
        << "9. Сохранить последний результат в файл\n"
        << "0. Выход\n";
}

static void printGraph(const Graph& g) {
    cout << "\nГраф: |L| = " << g.n << ", |R| = " << g.m
        << ", рёбер: " << g.edges << "\n";
    if (g.n > MAX_PRINT_VERTICES) {
        cout << "(граф слишком большой, список смежности не выводится)\n";
        return;
    }
    cout << "Список смежности (левая доля -> правая доля):\n";
    for (int u = 0; u < g.n; ++u) {
        cout << "  L" << u << " ->";
        if (g.adj[u].empty()) cout << " (нет рёбер)";
        for (size_t i = 0; i < g.adj[u].size(); ++i)
            cout << " R" << g.adj[u][i];
        cout << "\n";
    }
}

static void printMatching(const Graph& g, const MatchingResult& r) {
    cout << "Размер наибольшего паросочетания: " << r.size << "\n";
    if (r.size == g.n && r.size == g.m)
        cout << "Паросочетание совершенное.\n";
    else if (r.size == g.n)
        cout << "Все вершины левой доли сопоставлены.\n";

    int printed = 0;
    for (int u = 0; u < g.n; ++u) {
        if (r.matchLeft[u] == -1) continue;
        if (printed == MAX_PRINT_PAIRS) {
            cout << "  ... (показаны первые " << MAX_PRINT_PAIRS
                << " пар, полный список можно сохранить в файл)\n";
            break;
        }
        cout << "  L" << u << " - R" << r.matchLeft[u] << "\n";
        ++printed;
    }
}

// ---------------------------------------------------------------
// Замер времени
// ---------------------------------------------------------------

typedef MatchingResult(*MatchingAlgo)(const Graph&);

// Запускает алгоритм, возвращает время в миллисекундах
static double runTimed(MatchingAlgo algo, const Graph& g, MatchingResult& out) {
    auto start = chrono::high_resolution_clock::now();
    out = algo(g);
    auto finish = chrono::high_resolution_clock::now();
    return chrono::duration<double, milli>(finish - start).count();
}

// ---------------------------------------------------------------
// Пункты меню
// ---------------------------------------------------------------

static bool requireGraph(const Session& s) {
    if (!s.hasGraph) {
        cout << "Сначала загрузите, введите или сгенерируйте граф (пункты 1-3).\n";
        return false;
    }
    return true;
}

static void setGraph(Session& s, const Graph& g) {
    s.graph = g;
    s.hasGraph = true;
    s.hasResult = false;  // старый результат относился к другому графу
}

static void actionLoad(Session& s) {
    string filename = readLine("Имя файла: ");
    Graph g;
    string error;
    if (!loadGraph(filename, g, error)) {
        cout << "Не удалось загрузить граф: " << error << "\n";
        return;
    }
    setGraph(s, g);
    cout << "Граф загружен.\n";
    printGraph(s.graph);
}

static void actionManual(Session& s) {
    int n = readInt("Количество вершин в левой доле (1..100000): ", 1, 100000);
    int m = readInt("Количество вершин в правой доле (1..100000): ", 1, 100000);
    long long maxEdges = static_cast<long long>(n) * m;
    int e = readInt("Количество рёбер: ", 0, static_cast<int>(maxEdges < 1000000 ? maxEdges : 1000000));

    Graph g;
    initGraph(g, n, m);
    cout << "Вводите рёбра в формате: <левая вершина> <правая вершина>\n"
        << "(левые вершины 0.." << n - 1 << ", правые 0.." << m - 1 << ")\n";
    int count = 0;
    while (count < e) {
        int u, v;
        readTwoInts("Ребро " + to_string(count + 1) + ": ", 0, n - 1, 0, m - 1, u, v);
        if (!addEdge(g, u, v)) {
            cout << "Такое ребро уже есть, введите другое.\n";
            continue;
        }
        ++count;
    }
    setGraph(s, g);
    cout << "Граф создан.\n";
    printGraph(s.graph);
}

static void actionGenerate(Session& s) {
    int n = readInt("Количество вершин в левой доле (1..100000): ", 1, 100000);
    int m = readInt("Количество вершин в правой доле (1..100000): ", 1, 100000);
    long long maxEdges = static_cast<long long>(n) * m;
    long long cap = maxEdges < MAX_EDGES_EXPERIMENT ? maxEdges : MAX_EDGES_EXPERIMENT;
    int e = readInt("Количество рёбер (0.." + to_string(cap) + "): ", 0, static_cast<int>(cap));
    int seed = readInt("Seed генератора (целое число, для воспроизводимости): ", 0, 2000000000);

    Graph g;
    generateGraph(g, n, m, e, static_cast<unsigned>(seed));
    setGraph(s, g);
    cout << "Граф сгенерирован.\n";
    printGraph(s.graph);
}

static void actionShow(const Session& s) {
    if (!requireGraph(s)) return;
    printGraph(s.graph);
    if (s.hasResult) {
        cout << "\nПоследний результат (" << s.algoName << "):\n";
        printMatching(s.graph, s.result);
    }
}

static void actionRun(Session& s, MatchingAlgo algo, const string& name) {
    if (!requireGraph(s)) return;

    MatchingResult r;
    double ms = runTimed(algo, s.graph, r);

    cout << "\nАлгоритм: " << name << "\n";
    printMatching(s.graph, r);
    cout << fixed << setprecision(3) << "Время работы: " << ms << " мс\n";

    if (isValidMatching(s.graph, r))
        cout << "Проверка корректности: пройдена.\n";
    else
        cout << "ВНИМАНИЕ: паросочетание некорректно! Ошибка в алгоритме.\n";

    s.result = r;
    s.hasResult = true;
    s.algoName = name;
}

static void actionCompare(const Session& s) {
    if (!requireGraph(s)) return;

    MatchingResult rk, rh;
    double tk = runTimed(kuhn, s.graph, rk);
    double th = runTimed(hopcroftKarp, s.graph, rh);

    cout << "\n" << padRight("Алгоритм", 20) << padRight("Размер", 12)
        << padRight("Время, мс", 16) << "Проверка\n";
    cout << string(58, '-') << "\n";
    cout << fixed << setprecision(3) << left;
    cout << padRight("Кун", 20) << setw(12) << rk.size << setw(16) << tk
        << (isValidMatching(s.graph, rk) ? "ок" : "ОШИБКА") << "\n";
    cout << padRight("Хопкрофт-Карп", 20) << setw(12) << rh.size << setw(16) << th
        << (isValidMatching(s.graph, rh) ? "ок" : "ОШИБКА") << "\n";

    if (rk.size != rh.size)
        cout << "\nВНИМАНИЕ: размеры паросочетаний различаются! Ошибка в одном из алгоритмов.\n";
    else
        cout << "\nРазмеры паросочетаний совпадают.\n";
}

// Серия графов растущего размера: удобно для таблицы/графика в отчёте
static void actionExperiment() {
    cout << "\nСерия экспериментов: графы n x n со случайными рёбрами.\n";
    int n0 = readInt("Начальное n (1..100000): ", 1, 100000);
    int step = readInt("Шаг увеличения n (1..100000): ", 1, 100000);
    int cnt = readInt("Количество графов в серии (1..20): ", 1, 20);
    int deg = readInt("Среднее число рёбер на вершину (1..1000): ", 1, 1000);

    cout << "\n" << padRight("n", 10) << padRight("Рёбер", 12) << padRight("Размер", 12)
        << padRight("Кун, мс", 14) << padRight("Хопкрофт-Карп, мс", 20) << "Совпало\n";
    cout << string(76, '-') << "\n";

    for (int i = 0; i < cnt; ++i) {
        long long n = static_cast<long long>(n0) + static_cast<long long>(i) * step;
        long long edges = n * deg;
        if (n > 100000 || edges > n * n) edges = n * n;
        if (edges > MAX_EDGES_EXPERIMENT) {
            cout << "Для n = " << n << " граф слишком велик, серия остановлена.\n";
            break;
        }

        Graph g;
        generateGraph(g, static_cast<int>(n), static_cast<int>(n),
            static_cast<int>(edges), 12345u + static_cast<unsigned>(i));

        MatchingResult rk, rh;
        double tk = runTimed(kuhn, g, rk);
        double th = runTimed(hopcroftKarp, g, rh);

        bool ok = rk.size == rh.size && isValidMatching(g, rk) && isValidMatching(g, rh);
        cout << left << setw(10) << n << setw(12) << g.edges << setw(12) << rh.size
            << fixed << setprecision(3) << setw(14) << tk << setw(20) << th
            << (ok ? "да" : "НЕТ") << "\n";
    }
}

static void actionSave(const Session& s) {
    if (!requireGraph(s)) return;
    if (!s.hasResult) {
        cout << "Сначала найдите паросочетание (пункты 5 или 6).\n";
        return;
    }
    string filename = readLine("Имя файла для сохранения: ");
    ofstream out(filename);
    if (!out) {
        cout << "Не удалось открыть файл для записи.\n";
        return;
    }
    out << "Алгоритм: " << s.algoName << "\n"
        << "Граф: |L| = " << s.graph.n << ", |R| = " << s.graph.m
        << ", рёбер: " << s.graph.edges << "\n"
        << "Размер паросочетания: " << s.result.size << "\n"
        << "Пары (левая - правая):\n";
    for (int u = 0; u < s.graph.n; ++u)
        if (s.result.matchLeft[u] != -1)
            out << "L" << u << " - R" << s.result.matchLeft[u] << "\n";
    if (!out) {
        cout << "Ошибка при записи в файл.\n";
        return;
    }
    cout << "Результат сохранён в файл " << filename << "\n";
}

// ---------------------------------------------------------------
// main
// ---------------------------------------------------------------

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);  // чтобы русский текст отображался корректно
#endif

    Session session;
    setlocale(LC_ALL, "ru");
    while (true) {
        printMenu();
        int choice = readInt("Ваш выбор: ", 0, 9);
        switch (choice) {
        case 1: actionLoad(session); break;
        case 2: actionManual(session); break;
        case 3: actionGenerate(session); break;
        case 4: actionShow(session); break;
        case 5: actionRun(session, kuhn, "Кун"); break;
        case 6: actionRun(session, hopcroftKarp, "Хопкрофт-Карп"); break;
        case 7: actionCompare(session); break;
        case 8: actionExperiment(); break;
        case 9: actionSave(session); break;
        case 0:
            cout << "До свидания!\n";
            return 0;
        }
    }
}