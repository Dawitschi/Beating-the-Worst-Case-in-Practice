#pragma once

#include <string>
#include "framework/graph.hpp"

class Locality {
public:
    virtual ~Locality() = default;
    virtual double computeLocality(const Graph& G) = 0;
    virtual std::string localityName() = 0;
};

class CoreCentrality : public Locality {
    public:
    ~CoreCentrality() override = default;
    double computeLocality(const Graph &G) override ;
    std::string localityName() override;
};

//TODO: Write the header file for the respective centrality measure and add the corresponding cpp file also add it in cli/CMakeLists

class GlobalClusteringCoeff : public Locality {
public:
    ~GlobalClusteringCoeff() override = default;
    double computeLocality(const Graph& G) override;
    std::string localityName() override;
};

class LocalClusteringCoeff : public Locality {
public:
    ~LocalClusteringCoeff() override = default;
    double computeLocality(const Graph& G) override;
    std::string localityName() override;
};

class DetourDistance : public Locality {
public:
    ~DetourDistance() override = default;
    double computeLocality(const Graph& G) override;
    std::string localityName() override;
};