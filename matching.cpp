// matching.cpp: алгоритмы Куна и Хопкрофта-Карпа, проверка паросочетания.
// Файл ничего не выводит на экран: на вход граф, на выходе результат.

#include "matching.h"

#include <algorithm>
#include <climits>
#include <queue>

using namespace std;

// Считает число сопоставленных вершин левой доли
static int countMatched(const vector<int>& matchLeft) {
    int count = 0;
    for (size_t u = 0; u < matchLeft.size(); ++u)
        if (matchLeft[u] != -1) ++count;
    return count;
}

// ===============================================================
// Алгоритм Куна
// ===============================================================

// Рабочие данные алгоритма Куна
struct KuhnState {
    vector<int> matchRight;  // matchRight[v] = левая пара вершины v или -1
    vector<int> visited;     // visited[v] == u, если v уже посещена при поиске от u
};

// Пытается найти увеличивающую цепь, начиная с левой вершины u.
// Вместо обнуления массива "посещено" перед каждой вершиной используется
// отметка visited[v] == root: так не нужно заново заполнять массив размера m.
static bool tryKuhn(const Graph& g, KuhnState& st, int u, int root) {
    for (size_t i = 0; i < g.adj[u].size(); ++i) {
        int v = g.adj[u][i];
        if (st.visited[v] == root) continue;
        st.visited[v] = root;
        // v свободна или её текущую пару можно перекинуть на другую вершину
        if (st.matchRight[v] == -1 || tryKuhn(g, st, st.matchRight[v], root)) {
            st.matchRight[v] = u;
            return true;
        }
    }
    return false;
}

MatchingResult kuhn(const Graph& g) {
    KuhnState st;
    st.matchRight.assign(g.m, -1);
    st.visited.assign(g.m, -1);

    for (int u = 0; u < g.n; ++u)
        tryKuhn(g, st, u, u);

    MatchingResult r;
    r.matchRight = st.matchRight;
    r.matchLeft.assign(g.n, -1);
    for (int v = 0; v < g.m; ++v)
        if (st.matchRight[v] != -1)
            r.matchLeft[st.matchRight[v]] = v;
    r.size = countMatched(r.matchLeft);
    return r;
}

// ===============================================================
// Алгоритм Хопкрофта-Карпа
// ===============================================================

static const int INF = INT_MAX;

// Рабочие данные алгоритма Хопкрофта-Карпа
struct HKState {
    vector<int> matchLeft;   // пара левой вершины или -1
    vector<int> matchRight;  // пара правой вершины или -1
    vector<int> dist;        // номер слоя левой вершины в BFS (INF: недостижима)
    vector<size_t> next;     // next[u] = индекс следующего непросмотренного соседа u
};

// Обход в ширину от всех свободных левых вершин. Строит слои dist[].
// Возвращает true, если существует хотя бы одна увеличивающая цепь.
static bool bfs(const Graph& g, HKState& st) {
    queue<int> q;
    for (int u = 0; u < g.n; ++u) {
        if (st.matchLeft[u] == -1) {
            st.dist[u] = 0;
            q.push(u);
        }
        else {
            st.dist[u] = INF;
        }
    }

    bool found = false;
    while (!q.empty()) {
        int u = q.front();
        q.pop();
        for (size_t i = 0; i < g.adj[u].size(); ++i) {
            int v = g.adj[u][i];
            int w = st.matchRight[v];
            if (w == -1) {
                found = true;  // дошли до свободной правой вершины
            }
            else if (st.dist[w] == INF) {
                st.dist[w] = st.dist[u] + 1;
                q.push(w);
            }
        }
    }
    return found;
}

// Обход в глубину: ищет увеличивающую цепь от u строго по слоям BFS.
// Указатель next[u] гарантирует, что за одну фазу каждое ребро
// просматривается не более одного раза.
static bool dfs(const Graph& g, HKState& st, int u) {
    for (size_t& i = st.next[u]; i < g.adj[u].size(); ++i) {
        int v = g.adj[u][i];
        int w = st.matchRight[v];
        if (w == -1 || (st.dist[w] == st.dist[u] + 1 && dfs(g, st, w))) {
            st.matchLeft[u] = v;
            st.matchRight[v] = u;
            return true;
        }
    }
    st.dist[u] = INF;  // из u цепь не найдена, больше сюда не заходим
    return false;
}

MatchingResult hopcroftKarp(const Graph& g) {
    HKState st;
    st.matchLeft.assign(g.n, -1);
    st.matchRight.assign(g.m, -1);
    st.dist.assign(g.n, INF);
    st.next.assign(g.n, 0);

    // Каждая итерация цикла (фаза) увеличивает паросочетание
    // сразу на несколько непересекающихся цепей.
    while (bfs(g, st)) {
        fill(st.next.begin(), st.next.end(), 0);
        for (int u = 0; u < g.n; ++u)
            if (st.matchLeft[u] == -1)
                dfs(g, st, u);
    }

    MatchingResult r;
    r.matchLeft = st.matchLeft;
    r.matchRight = st.matchRight;
    r.size = countMatched(r.matchLeft);
    return r;
}

// ===============================================================
// Проверка корректности
// ===============================================================

bool isValidMatching(const Graph& g, const MatchingResult& r) {
    if (static_cast<int>(r.matchLeft.size()) != g.n) return false;
    if (static_cast<int>(r.matchRight.size()) != g.m) return false;

    int pairs = 0;
    for (int u = 0; u < g.n; ++u) {
        int v = r.matchLeft[u];
        if (v == -1) continue;
        if (v < 0 || v >= g.m) return false;
        // пара должна быть настоящим ребром графа
        if (find(g.adj[u].begin(), g.adj[u].end(), v) == g.adj[u].end()) return false;
        // и взаимно согласована: тогда правая вершина не может войти в две пары
        if (r.matchRight[v] != u) return false;
        ++pairs;
    }

    for (int v = 0; v < g.m; ++v) {
        int u = r.matchRight[v];
        if (u == -1) continue;
        if (u < 0 || u >= g.n) return false;
        if (r.matchLeft[u] != v) return false;
    }

    return pairs == r.size;
}