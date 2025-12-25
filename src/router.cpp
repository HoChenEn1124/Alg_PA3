// router.cpp
#include "router.h"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>

namespace {

constexpr int OVERFLOW_WEIGHT = 100000;

int totalVertices(const Grid &grid) {
    return grid.numLayers() * grid.xSize() * grid.ySize();
}

char normalizeDir(char d) {
    return static_cast<char>(std::toupper(static_cast<unsigned char>(d)));
}

std::vector<Coord3D> reconstructPath(
    const Grid &grid,
    int sourceIdx,
    int targetIdx,
    const std::vector<int> &prev
) {
    std::vector<Coord3D> path;
    int temp = targetIdx;
    while (temp != -1){
        Coord3D temp_cor = grid.fromIndex(temp);
        path.push_back(temp_cor);
        if (temp == sourceIdx)
            break;
        temp = prev[temp];
    }
    std::reverse(path.begin(), path.end());
    return path;
    // TODO: Starting from targetIdx, follow the `prev` parent array (produced by
    // dijkstra) until you reach sourceIdx or hit -1. You should store each vertex
    // index you visit so you can reverse the order later. Use grid.fromIndex(idx)
    // to convert each flat index back to a Coord3D {layer, col, row}. The resulting
    // vector should go from the source coordinate to the target coordinate.
    // Return an empty vector if the target is unreachable (i.e., prev chain does
    // not lead back to the source).
}

std::vector<Coord3D> buildFallbackPath(const Grid &grid, const Net &net) {
    
    // TODO: Produce a deterministic Manhattan-style backup route when Dijkstra fails. 
    // Start from net.pin1 (source) and peek at grid.layerInfo(layer).direction to decide whether you need to swap layers
    // so that the preferred direction (H or V) matches the axis you are about to walk. 
    // Move one gcell at a time by incrementing/decrementing Coord3D::col for horizontal moves and Coord3D::row for vertical moves until you reach net.pin2.
    // Whenever you change layer, append the intermediate Coord3D so downstream code can emit via segments.
    // Return the ordered list of coordinates from source to target.
    return {};
}

void updateDemandAlongPath(
    Grid &grid,
    int netId,
    const std::vector<Coord3D> &coords
) {
    for (const Coord3D &c : coords) {
        grid.addDemandForNetGCell(netId, c.layer, c.col, c.row);
    }
}

} // namespace

Graph buildGraphFromGrid(const Grid &grid) {
    Graph g(totalVertices(grid));

    for (int layer = 0; layer<2; layer++){
        char dir = grid.layerInfo(layer).direction;
        for (int col = 0; col < grid.xSize(); col++){
            for (int row = 0; row < grid.ySize(); row++){
                if (dir == 'H'){
                    int u = grid.gcellIndex(layer, col, row);
                    if (col + 1 < grid.xSize()){
                        int v =grid.gcellIndex(layer, col + 1, row);
                        int cost = grid.horizontalDist(col);
                        g.addEdge(u, v, cost);
                        g.addEdge(v, u, cost);
                    }
                }
                else if (dir == 'V'){
                    int u = grid.gcellIndex(layer, col, row);
                    if (row + 1 < grid.ySize()){
                        int v =grid.gcellIndex(layer, col, row + 1);
                        int cost = grid.verticalDist(row);
                        g.addEdge(u, v, cost);
                        g.addEdge(v, u, cost);
                    }
                }
                if (grid.numLayers() > 1 && layer > 0){
                    int u = grid.gcellIndex(layer, col, row);
                    int v = grid.gcellIndex(layer - 1, col, row);
                    int cost = grid.wlViaCost();
                    g.addEdge(u, v, cost);
                    g.addEdge(v, u, cost);
                }
            }
        }
    }
    // TODO: Build the routing graph by iterating over layers/rows/cols and calling
    // grid.gcellIndex(layer, col, row) to convert 3D coordinates into vertex ids.
    // Use grid.layerInfo(layer).direction to determine whether the preferred track direction is horizontal or vertical, 
    // and add edges with g.addEdge(u, v, cost) using the wire length returned by grid.horizontalDist(col) / grid.verticalDist(row).
    // Remember to add via edges between layers when grid.numLayers() > 1, using grid.wlViaCost() as the edge weight.

    return g;
}

std::vector<int> computeVertexCost(const Grid &grid) {
    const int total = totalVertices(grid);
    std::vector<int> costs(total, 0);

    for (int i = 0; i < total; i++){
        Coord3D temp = grid.fromIndex(i);
        int demand = grid.demand(temp.layer, temp.col, temp.row);
        int capacity = grid.capacity(temp.layer, temp.col, temp.row);
        int overflow = demand - capacity;
        int cost;
        if (demand == 0){
            cost = 0;
        }
        else if (demand < capacity/2){
            cost = (capacity - demand);
        }
        else if (demand < capacity){
            cost = demand * capacity;
        }
        else{
            cost = OVERFLOW_WEIGHT * overflow;
        }
        costs[i] = cost;
    }
    // TODO: Translate the 1D vertex index back to (layer, col, row) with grid.fromIndex(idx) 
    // and penalize vertices whose demand would overflow their capacity. 
    // Use grid.demand() / grid.capacity() and OVERFLOW_WEIGHT as the per-unit overflow penalty.

    return costs;
}

char SegmentDirection(const Segment &seg) {
    if (seg.from.layer != seg.to.layer) {
        return 'Z'; // via
    } else if (seg.from.row == seg.to.row) {
        return 'H'; // horizontal
    } else if (seg.from.col == seg.to.col) {
        return 'V'; // vertical
    } else {
        throw std::runtime_error("Invalid segment with non-axis-aligned movement");
    }
}

RoutingResult runRouting(
    Grid &grid,
    const std::vector<Net> &nets
) {
    RoutingResult result;
    result.nets.reserve(nets.size());

    grid.resetDemand();
    Graph graph = buildGraphFromGrid(grid);

    for (size_t netIdx = 0; netIdx < nets.size(); ++netIdx) {
        const Net &net = nets[netIdx];
        RoutedNet routed;
        routed.name = net.name;

        int src = grid.gcellIndex(net.pin1.layer, net.pin1.col, net.pin1.row);
        int dst = grid.gcellIndex(net.pin2.layer, net.pin2.col, net.pin2.row);

        std::vector<int> predecessors;
        std::vector<int> costs = computeVertexCost(grid);
        // TODO: integrate the per-vertex penalty into your search.


        std::vector<Coord3D> path;

        std::vector<int> dist = dijkstra(graph, src, dst, costs, &predecessors);
        path = reconstructPath(grid, src, dst, predecessors);
        // TODO: Run Dijkstra on `graph` from src -> dst (see graph.h for Graph usage).
        // Use reconstructPath(grid, src, dst, predecessors) once you have the parent
        // array produced by dijkstra(...) and only fall back if no legal path exists.

        if (path.empty()) {
            std::cerr << "Warning: using fallback routing for " << net.name << "\n";
            path = buildFallbackPath(grid, net);
        }

        char seg_dir;
        for (size_t i = 1; i < path.size(); ++i) {
            auto from = path[i - 1];
            auto to = path[i];
            auto current_seg = Segment{from, to};
            if (routed.segments.empty()){
                routed.segments.push_back(current_seg);
                seg_dir = SegmentDirection(current_seg);
            }
            else{
                char cur_dir = SegmentDirection(current_seg);
                if (cur_dir == seg_dir){
                    routed.segments.back().to = to;
                }
                else{
                    routed.segments.push_back(current_seg);
                    seg_dir = cur_dir;
                }
            }
        }
        result.nets.push_back(routed);

        // TODO: After a successful route, call updateDemandAlongPath() so that subsequent nets see the updated usage when computeVertexCost(...) is rerun.
        updateDemandAlongPath(grid, static_cast<int>(netIdx), path);
    }

    return result;
}

bool writeRouteFile(const std::string &filename, const RoutingResult &result) {
    std::ofstream fout(filename);
    if (!fout) return false;

    for (const RoutedNet &net : result.nets) {
        fout << net.name << "\n";
        fout << "(\n";
        for (const Segment &seg : net.segments) {
            fout << seg.from.layer << " " << seg.from.col << " " << seg.from.row << " "
                 << seg.to.layer << " " << seg.to.col << " " << seg.to.row << "\n";
        }
        fout << ")\n";
    }

    return true;
}
