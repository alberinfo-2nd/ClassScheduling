#include "Graph.hpp"
#include "Class.hpp"
#include <algorithm>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

Graph::Graph(const std::vector<Class>& classes)
    : vertices(classes.size()),
      adjacencyList(classes.size()),
      classes(classes.size())
{
    this->classes = classes;

    for(int i = 0; i < classes.size(); i++) {
        vertices[i].color.startBlock = 0;
        vertices[i].color.pattern = getPossiblePatterns(classes[i].frequency)[0];
    }
}

void Graph::printGraph() {
    for (int i = 0; i < getVertexCount(); i++) {
        std::cout << classes[i].CRN
                  << " (" << classes[i].courseCode << ") -> ";

        for (auto neighbor : getNeighbors(i)) {
            std::cout << (neighbor.second ? '~' : '\0') << classes[neighbor.first].CRN << " ";
        }

        std::cout << std::endl;
    }

    std::cout << std::endl << "TIMESHEETS" << std::endl;

    for (int i = 0; i < getVertexCount(); i++) {
        int time = DAY_START + vertices[i].color.startBlock * BLOCK_SIZE;

        std::cout << classes[i].CRN
                  << " (" << classes[i].courseCode << "):  "
                  << vertices[i].color.pattern << ", " << time / 60 << ":" << time % 60;

        std::cout << std::endl;
    }
}

void Graph::readRestrictions(std::string filename) {
    std::ifstream restrictions(filename); //For now assume the filename exists
    std::string line;
    getline(restrictions, line);

    while(getline(restrictions, line)) {
        std::vector<std::pair<int, bool>> CRNList; // std::pair<vertex, soft>

        bool isSoft = false;

        std::stringstream ss(line);
        std::string field = "";
        getline(ss, field, ','); //Type

        if(field[0] == '~') {
            isSoft = true;
            field.erase(field.begin()); //Erase ~   
        }

        if(field == "Professor" || field == "SharedStudent" || field == "SharedClassroom") {
            while(getline(ss, field, ',')) {
                bool isSoftLocal = false;

                if(field[0] == '~') {
                    isSoftLocal = true;
                    field.erase(field.begin());
                }

                CRNList.push_back({std::stoi(field), isSoft || isSoftLocal});
            }

            for(int i = 0; i < CRNList.size(); i++) {
                for(int j = i + 1; j < CRNList.size(); j++) {
                    //Edge is soft if the whole restriction is soft or if the edge is soft for both i and j.
                    this->addEdge(findVertexByCRN(CRNList[i].first), findVertexByCRN(CRNList[j].first), isSoft || (CRNList[i].second && CRNList[j].second));
                }
            }
        } else if(field == "EndBefore" || field == "StartAfter") {
            std::string time = "";
            getline(ss, time, ',');

            int colonPos = time.find(':');
            int timeInMinutes = std::stoi(time.substr(0,colonPos)) * 60 + std::stoi(time.substr(colonPos+1));
            int timeInBlock = (timeInMinutes - DAY_START) / BLOCK_SIZE;

            Class sentinelClass = Class();
            Color sentinelColor = {.pattern = M, .startBlock = 0}; //Pattern is ignored for sentinel vertices.
            if(field == "EndBefore") {
                sentinelClass.length = DAY_END-timeInMinutes;
                sentinelColor.startBlock = timeInBlock;
            } else if(field == "StartAfter") {
                sentinelClass.length = timeInMinutes-DAY_START-BLOCK_SIZE;
                sentinelColor.startBlock = 0;
            }

            int newVertex = addVertex(sentinelClass, sentinelColor);

            while(getline(ss, field, ',')) {
                bool isSoftLocal = false;

                if(field[0] == '~') {
                    isSoftLocal = true;
                    field.erase(field.begin());
                }

                CRNList.push_back({std::stoi(field), isSoft || isSoftLocal});
            }

            for(int i = 0; i < CRNList.size(); i++) {
                //Since its a connection to a sentinel vertex, we can make the soft restriction one sided.
                this->addEdge(findVertexByCRN(CRNList[i].first), newVertex, CRNList[i].second);
            }
        }
    }
}

//We assume addVertex will be mainly used for sentinel vertices, so a preconfigured color can be passed. The algorithm does not try to change colors of sentinel vertices (CRN00000)
int Graph::addVertex(Class newClass, Color color) {
    this->classes.push_back(newClass);
    this->vertices.push_back({.color = color});
    this->adjacencyList.resize(this->adjacencyList.size()+1);

    return this->adjacencyList.size()-1;
}

void Graph::addEdge(int u, int v, bool soft = false) {
    if (u < 0 || v < 0 ||
        u >= getVertexCount() ||
        v >= getVertexCount()
    ) return;

    //Prevent multigraphs
    if (u == v) return;
    if (hasEdge(u, v)) return;

    adjacencyList[u].push_back({v, soft});
    adjacencyList[v].push_back({u, soft});
}

void Graph::removeEdge(int u, int v) {
    if (!hasEdge(u, v)) return;

    adjacencyList[u].erase(
        std::ranges::find(
            adjacencyList[u],
            v,
            &std::pair<int, bool>::first
        )
    );

    adjacencyList[v].erase(
        std::ranges::find(
            adjacencyList[v],
            u,
            &std::pair<int, bool>::first
        )
    );
}

bool Graph::hasEdge(int u, int v) const {
    return std::ranges::find(
        adjacencyList[u],
        v,
        &std::pair<int, bool>::first
    ) != adjacencyList[u].end();
}

int Graph::getVertexCount() const {
    return adjacencyList.size();
}

std::vector<std::pair<int, bool>> Graph::getNeighbors(int vertex) const {
    if (vertex < 0 || vertex >= getVertexCount())
        return {};

    auto adj = adjacencyList[vertex];
    std::sort(adj.begin(), adj.end(), [&](std::pair<int, bool> a, std::pair<int, bool> b) {
        return this->vertices[a.first].color.startBlock < this->vertices[b.first].color.startBlock;
    });

    return adj;
}

int Graph::getDegree(int vertex) const {
    //Same as in addEdge, would this happen..?
    // if (vertex < 0 || vertex >= getVertexCount())
    //     return -1;

    return adjacencyList[vertex].size();
}

int Graph::findVertexByCRN(int CRN) const {
    for(int i = 0; i < getVertexCount(); i++) {
        if(classes[i].CRN == CRN) return i;
    }

    return -1;
}

Color Graph::findMinColor(int vertexIdx, const std::vector<std::pair<int, bool>>& neighbors) {
    struct Color currChoice = {getPossiblePatterns(classes[vertexIdx].frequency)[0], 0};//vertices[vertexIdx].color;
    bool foundColor = true;
    for(MeetingPattern p : getPossiblePatterns(this->classes[vertexIdx].frequency)) {
        currChoice = {p, 0};

        foundColor = true;
        bool keepColoring = false;
        do {
            keepColoring = false;
            if(DAY_START + currChoice.startBlock * BLOCK_SIZE + classes[vertexIdx].length > DAY_END) { //If the class would finish after the last class has to end
                // currChoice = vertices[vertexIdx].color;
                foundColor = false;
                break; // Go to next meeting pattern
            }

            for(std::pair<int, bool> neighbor : neighbors) {
                int neighborIdx = neighbor.first;
                //Ignore pattern for sentinel vertices. If pattern with this neighbor does not overlap then don't check the times!
                if(classes[neighborIdx].CRN && !(p & vertices[neighborIdx].color.pattern)) continue;

                //If a ends after b starts or viceversa, then the colors are clashing. Recolor!
                //BTW, just in case we use >= so that we give at least 1 time period of difference between classes. May change later!
                if(currChoice.startBlock * BLOCK_SIZE <= vertices[neighborIdx].color.startBlock * BLOCK_SIZE + classes[neighborIdx].length && vertices[neighborIdx].color.startBlock * BLOCK_SIZE <= currChoice.startBlock * BLOCK_SIZE + classes[vertexIdx].length) {
                    currChoice.startBlock =  vertices[neighborIdx].color.startBlock + classes[neighborIdx].length / BLOCK_SIZE + (classes[neighborIdx].length % BLOCK_SIZE ? 1 : 0) + 1; //Add one just in case...?
                    keepColoring = true;
                    break;
                }
            }
        } while(keepColoring);

        if(foundColor) break;
    }

    //PROBLEM!!!
    if(!foundColor) {
        int x = 0;  //Debug statemnt
        currChoice = {getPossiblePatterns(classes[vertexIdx].frequency)[0], 0}; //Set currChoice back to default and pray.
    }

    return currChoice;
}

std::pair<bool, bool> validateColor(Graph& G, int a, int b) {
    std::pair<bool, bool> res = {true, true};

    if(G.classes[a].CRN && DAY_START + G.vertices[a].color.startBlock * BLOCK_SIZE + G.classes[a].length > DAY_END) res.first = false;
    if(G.classes[b].CRN && DAY_START + G.vertices[b].color.startBlock * BLOCK_SIZE + G.classes[b].length > DAY_END) res.second = false;

    if(!res.first || !res.second) return res;

    if(G.classes[a].CRN && G.classes[b].CRN && !(G.vertices[a].color.pattern & G.vertices[b].color.pattern)) return res; //If neither vertex is a sentinel and their patterns don't line up then there is no problem.

    //If times overlap, then the colors clash.
    if(G.vertices[a].color.startBlock * BLOCK_SIZE <= G.vertices[b].color.startBlock * BLOCK_SIZE + G.classes[b].length && G.vertices[b].color.startBlock * BLOCK_SIZE <= G.vertices[a].color.startBlock * BLOCK_SIZE + G.classes[a].length) res.first = false;
    return res;
}

//List of non-adjacent vertices whose colors clash.
std::vector<int> validateGraph(Graph& G) {
    std::vector<int> troubleVertices(0);
    std::vector<int> ignoreVertices(0);

    for(int i = 0; i < G.getVertexCount(); i++) {
        if(std::find(ignoreVertices.begin(), ignoreVertices.end(), i) != ignoreVertices.end()) continue;
        if(!G.classes[i].CRN) continue; //Ignore sentinel vertices ? not like we can change them, and if they class we can always approach it from the other side.

        auto neighbors = G.getNeighbors(i);
        for(auto neighbor : neighbors) {
            std::pair<bool, bool> colorOK = validateColor(G, i, neighbor.first);
            if(colorOK.first && colorOK.second) continue;

            //If the first vertex is wrong or two times clash, push the first one and ignore the neighbor
            if(!colorOK.first) {
                troubleVertices.push_back(i);
                ignoreVertices.push_back(neighbor.first);
            } else if(!colorOK.second) { // Else the second vertex is wrong, so push it.
                troubleVertices.push_back(neighbor.first);
                ignoreVertices.push_back(i);
            }
        }
    }

    return troubleVertices;
}

//Greedy Coloring inspired by https://arxiv.org/pdf/1505.05825
bool Graph::recolorGraph() {
    for(int i = 0; i < getVertexCount(); i++) {
        for(int i = 0; i < getVertexCount(); i++) {
            if(classes[i].CRN == 0) continue; //We do not want to change a sentinel vertex color.
            auto neighbors = getNeighbors(i);
            this->vertices[i].color = findMinColor(i, neighbors);
        }
    }

    auto validation = validateGraph(*this);
    if(validation.size() == 0) return true;

    for(int i = 0; i < validation.size(); i++) {
        int troubleVertex = validation[i];

        Graph copy = *this;
        //For every soft edge of this vertex
        for(auto it = adjacencyList[troubleVertex].begin(); it != adjacencyList[troubleVertex].end(); it++) {
            if(!it->second) continue; //If edge is hard, then we cant remove it!

            //Remove soft edge
            adjacencyList[troubleVertex].erase(it);

            //Recolor
            bool result = recolorGraph();

            //If recolor == true, then set that as the result and exit
            if(result) {
                validation = validateGraph(*this); //Maybe our trouble vertices changed?
                i = 0;
                break; //Graph is already modified
            }

            //if recolor == false , then restore graph and try next soft edge
            *this = copy;
        }

        //If no soft edges left, then ??
    }

    //I guess if there are still trouble vertices then we kinda have trouble....
    return !validation.size();
}