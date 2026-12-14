#pragma once
#include <tuple>

#include "graph.hpp"

struct iFubResult{
public:
    int numberOfBFS;
    int diameter;
};

iFubResult iFubWithMaxDeg(const Graph& G);
iFubResult iFubWithTwoSweep(const Graph& G);


iFubResult iFub(const Graph& G, node c);