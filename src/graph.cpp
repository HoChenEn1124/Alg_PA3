// graph.cpp
#include "graph.h"
#include <functional>
#include <queue>
#include <stdexcept>
#include <utility>

Graph::Graph() = default;

Graph::Graph(int numVertices) {
    resize(numVertices);
}

void Graph::resize(int numVertices) {
    adj_.assign(numVertices, {});
}

void Graph::addEdge(int u, int v, int baseCost) {
    // TODO: add edge (u, v) between GCell u and v with baseCosts to the graph
    Edge e;
    e.to = v;
    e.baseCost = baseCost;
    adj_[u].push_back(e);
}

std::vector<int> dijkstra(
    const Graph &g,
    int source,
    int dst,
    std::vector<int> costs,
    std::vector<int> *outPrev
) {
    const int n = g.numVertices();
    std::vector<int> dist(n, INF);
    std::vector<int> prev(n, -1);

    // TODO: implement Dijkstra's algorithm to compute shortest paths from source
    std::priority_queue<std::pair<int,int>, std::vector<std::pair<int,int>>, std::greater<std::pair<int,int>>> Q;
    dist[source] = 0;
    Q.push({0,source});
    while(!Q.empty()){
        auto d = Q.top().first;
        auto u = Q.top().second;
        if (u == dst){
            break;
        }
        Q.pop();
        if (d > dist[u]){
            continue;
        }
        for (auto &e : g.adj(u)){
            int v = e.to;
            int cost = dist[u] + e.baseCost + costs[v];
            if (dist[v] > cost){
                dist[v] = cost;
                prev[v] = u;
                Q.push({dist[v], v});
            }
        }
    }
    if (outPrev) {
        *outPrev = std::move(prev);
    }
    return dist;
}
