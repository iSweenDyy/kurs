// matching.h: алгоритмы поиска наибольшего паросочетания в двудольном графе.

#ifndef MATCHING_H
#define MATCHING_H

#include <vector>

#include "graph.h"

// Результат работы алгоритма.
struct MatchingResult {
    int size = 0;                // число пар в паросочетании
    std::vector<int> matchLeft;  // matchLeft[u]  = правая вершина, парная u, или -1
    std::vector<int> matchRight; // matchRight[v] = левая вершина, парная v, или -1
};

// Алгоритм Куна: поиск увеличивающих цепей обходом в глубину. O(V * E).
MatchingResult kuhn(const Graph& g);

// Алгоритм Хопкрофта-Карпа: обход в ширину строит слои, затем обход в глубину
// находит набор непересекающихся кратчайших увеличивающих цепей. O(E * sqrt(V)).
MatchingResult hopcroftKarp(const Graph& g);

// Проверяет корректность паросочетания:
//  - массивы имеют правильный размер;
//  - каждая пара (u, v) является ребром графа;
//  - соответствие взаимно согласовано (matchLeft и matchRight), то есть
//    каждая вершина входит не более чем в одну пару;
//  - поле size равно реальному числу пар.
bool isValidMatching(const Graph& g, const MatchingResult& r);

#endif