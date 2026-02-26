#pragma once
#include <map>
#include <vector>
#include <string>
#include "stock.h"

namespace fre
{
    std::vector<std::string> sampleStocks(const std::map<std::string, stock>& group, int M);

    std::vector<double> computeReturns(const std::vector<double>& price);

    bool hasEnoughHistory(const stock& s);

    std::vector<double> computeAbnormal(const std::vector<double>& Ri, const std::vector<double>& Rm);

    std::vector<double> computeAAR(const Matrix& AR_matrix);

    std::vector<double> computeCAARFromAAR(const std::vector<double>& AAR);

    void runBootstrap(const std::map<std::string, stock>& group,
                      const stock& benchmark,
                      int N,
                      int numSamples,
                      int numIterations,
                      std::vector<double>& avgAAR,
                      std::vector<double>& stdAAR,
                      std::vector<double>& avgCAAR,
                      std::vector<double>& stdCAAR);

}
