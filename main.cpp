#include "Class.hpp"
#include "Graph.hpp"

int main() {
    auto classes = readClasses("Classes.txt");
    Graph G = Graph(classes);
    G.readRestrictions("Restrictions.txt");
    bool result = G.recolorGraph();
    if(!result) std::cout << "NOTICE: Timesheet is invalid, and should therefore not be used." << std::endl;
    G.printGraph();

    return 0;
}