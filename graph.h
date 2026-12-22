// graph.h: двудольный граф и операции над ним.

#ifndef GRAPH_H
#define GRAPH_H

#include <string>
#include <vector>

// Двудольный граф. Вершины левой доли нумеруются 0..n-1, правой 0..m-1.
// Ребро (u, v) соединяет левую вершину u с правой вершиной v.
struct Graph {
    int n = 0;      // размер левой доли
    int m = 0;      // размер правой доли
    int edges = 0;  // число рёбер
    std::vector<std::vector<int>> adj;  // adj[u] = правые соседи левой вершины u
};

// Создаёт пустой граф с долями размеров n и m (старое содержимое удаляется).
void initGraph(Graph& g, int n, int m);

// Добавляет ребро (u, v). Возвращает false, если номера вершин вне диапазона
// или такое ребро уже есть (в этом случае граф не меняется).
bool addEdge(Graph& g, int u, int v);

// Читает граф из текстового файла. Формат:
//   n m e
//   u1 v1
//   ...
//   ue ve
// При успехе возвращает true. При ошибке возвращает false и записывает
// описание проблемы в error; граф g при этом не изменяется.
bool loadGraph(const std::string& filename, Graph& g, std::string& error);

// Генерирует случайный граф ровно с edges различными рёбрами
// (если edges > n*m, берётся n*m). Одинаковый seed даёт одинаковый граф.
void generateGraph(Graph& g, int n, int m, int edges, unsigned seed);

#endif
