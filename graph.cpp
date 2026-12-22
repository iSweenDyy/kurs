// graph.cpp: реализация операций над двудольным графом.
// Этот файл ничего не выводит на экран: ошибки возвращаются через параметры.

#include "graph.h"

#include <algorithm>
#include <fstream>
#include <random>
#include <unordered_set>

using namespace std;

// Ограничения совпадают с ограничениями ввода в main.cpp
static const long long MAX_SIDE = 100000;

void initGraph(Graph& g, int n, int m) {
    g.n = n;
    g.m = m;
    g.edges = 0;
    g.adj.assign(n, vector<int>());
}

bool addEdge(Graph& g, int u, int v) {
    if (u < 0 || u >= g.n || v < 0 || v >= g.m) return false;

    // Проверка на дубликат: линейный просмотр списка соседей вершины u
    const vector<int>& nb = g.adj[u];
    if (find(nb.begin(), nb.end(), v) != nb.end()) return false;

    g.adj[u].push_back(v);
    g.edges++;
    return true;
}

bool loadGraph(const string& filename, Graph& g, string& error) {
    ifstream in(filename);
    if (!in) {
        error = "файл \"" + filename + "\" не найден или недоступен для чтения";
        return false;
    }

    // Заголовок: n m e
    long long n, m, e;
    if (!(in >> n >> m >> e)) {
        error = "первая строка должна содержать три целых числа: |L| |R| число_рёбер";
        return false;
    }
    if (n < 1 || n > MAX_SIDE || m < 1 || m > MAX_SIDE) {
        error = "размеры долей должны быть от 1 до " + to_string(MAX_SIDE);
        return false;
    }
    if (e < 0 || e > n * m) {
        error = "число рёбер должно быть от 0 до |L|*|R| = " + to_string(n * m);
        return false;
    }

    // Строим граф во временной переменной, чтобы не испортить g при ошибке
    Graph tmp;
    initGraph(tmp, static_cast<int>(n), static_cast<int>(m));

    for (long long i = 1; i <= e; ++i) {
        long long u, v;
        if (!(in >> u >> v)) {
            error = "не удалось прочитать ребро №" + to_string(i) +
                " (в заголовке указано рёбер: " + to_string(e) + ")";
            return false;
        }
        if (u < 0 || u >= n || v < 0 || v >= m) {
            error = "ребро №" + to_string(i) + " (" + to_string(u) + ", " + to_string(v) +
                "): номер вершины вне диапазона (левые 0.." + to_string(n - 1) +
                ", правые 0.." + to_string(m - 1) + ")";
            return false;
        }
        if (!addEdge(tmp, static_cast<int>(u), static_cast<int>(v))) {
            error = "ребро №" + to_string(i) + " (" + to_string(u) + ", " + to_string(v) +
                ") повторяется";
            return false;
        }
    }

    // Лишние данные в конце файла почти наверняка означают ошибку в заголовке
    string extra;
    if (in >> extra) {
        error = "в файле больше рёбер, чем указано в заголовке (" + to_string(e) + ")";
        return false;
    }

    g = tmp;
    return true;
}

void generateGraph(Graph& g, int n, int m, int edges, unsigned seed) {
    initGraph(g, n, m);

    long long total = static_cast<long long>(n) * m;  // число возможных рёбер
    long long need = edges;
    if (need < 0) need = 0;
    if (need > total) need = total;

    mt19937 rng(seed);
    uniform_int_distribution<int> distU(0, n - 1);
    uniform_int_distribution<int> distV(0, m - 1);

    if (need * 2 <= total) {
        // Разреженный граф: выбираем случайные пары, повторы отбрасываем.
        // Пара (u, v) кодируется одним числом u*m + v.
        unordered_set<long long> used;
        used.reserve(static_cast<size_t>(need) * 2);
        while (static_cast<long long>(used.size()) < need) {
            int u = distU(rng);
            int v = distV(rng);
            if (used.insert(static_cast<long long>(u) * m + v).second) {
                g.adj[u].push_back(v);
                g.edges++;
            }
        }
    }
    else {
        // Плотный граф: проще выбрать рёбра, которых НЕ будет.
        // Отметка present[u*m+v] == true означает, что ребро остаётся.
        vector<bool> present(static_cast<size_t>(total), true);
        long long toRemove = total - need;
        while (toRemove > 0) {
            int u = distU(rng);
            int v = distV(rng);
            size_t code = static_cast<size_t>(u) * m + v;
            if (present[code]) {
                present[code] = false;
                --toRemove;
            }
        }
        for (int u = 0; u < n; ++u) {
            for (int v = 0; v < m; ++v) {
                if (present[static_cast<size_t>(u) * m + v]) {
                    g.adj[u].push_back(v);
                    g.edges++;
                }
            }
        }
    }
}