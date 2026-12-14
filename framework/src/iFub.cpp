//
// Created by Antonia Heiming on 14.12.26.
//

#include "../include/framework/iFub.h"


iFubResult iFubWithMaxDeg(const Graph& G) {
    int nodeWithMaxDeg = 0;
    int maxDeg = 0;
    for (int n= 0; n< G.n(); n++) {
        if (G.degree(n) > maxDeg) {
            maxDeg = G.degree(n);
            nodeWithMaxDeg = n;
        }
    }
    return iFub(G,nodeWithMaxDeg);
}

iFubResult iFubWithTwoSweep(const Graph& G) {
    //TODO twoSweep
}

iFubResult iFub(const Graph& G, node c) {
    //TODO iFub
}
