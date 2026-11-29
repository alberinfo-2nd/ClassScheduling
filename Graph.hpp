#ifndef GRAPH_HPP
#define GRAPH_HPP

#include <vector>
#include "Class.hpp"

//Color is a composite of what days and what time a class meets 
struct Color {
    MeetingPattern pattern;
    int startBlock;
};

struct Vertex {
    struct Color color;
};

class Graph {
public:
    std::vector<Class> classes;
    std::vector<Vertex> vertices;
    std::vector<std::vector<std::pair<int, bool>>> adjacencyList; //Adjacency list + pair to add soft edges


    Graph(const std::vector<Class>& classes);
    void printGraph();
    void readRestrictions(std::string filename);

    int addVertex(Class newClass, Color color);
    void addEdge(int u, int v, bool soft);
    void removeEdge(int u, int v);
    bool hasEdge(int u, int v) const;
    int getVertexCount() const;
    std::vector<std::pair<int, bool>> getNeighbors(int vertex) const;
    int getDegree(int vertex) const;
    int findVertexByCRN(int CRN) const;

    bool colorConflict(int a, int b);
    Color findMinColor(int vertexIdx, const std::vector<std::pair<int, bool>>& neighbors);
    bool recolorGraph();
};

#endif