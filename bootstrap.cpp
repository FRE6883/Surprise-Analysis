#include "bootstrap.h"
#include <random>
#include <algorithm>
#include <cmath>
#include <stdexcept>

using namespace std;

namespace fre
{
    vector<string> sampleStocks(const map<string, stock>& group, int M)
    {
        vector<string> tickers;
        for (auto& kv : group)
            if (kv.second.getAdjustedClose().size() > 0)
                tickers.push_back(kv.first);

        if ((int)tickers.size() < M) {
            M = (int)tickers.size();
            if (M == 0)
                throw runtime_error("No stocks with price data available!");
        }

        random_device rd;
        mt19937 gen(rd());
        shuffle(tickers.begin(), tickers.end(), gen);

        return vector<string>(tickers.begin(), tickers.begin() + M);
    }


    vector<double> computeReturns(const vector<double>& price)
    {
    vector<double> R={0.0};
    for (size_t i = 1; i < price.size(); ++i) {

        if (price[i-1] > 0.000001) {
            R.push_back(log(price[i] / price[i - 1]));
        } else {
            R.push_back(0.0);
            cout << "divided by zero!"<<endl;
        }
    }
    return R;
    }

    
    bool hasEnoughHistory(const stock& s)
    {
        return s.getAdjustedClose().size() >= 2;
    }


    vector<double> computeAbnormal(const vector<double>& Ri,
                                   const vector<double>& Rm)
    {
        size_t len = min(Ri.size(), Rm.size());
        vector<double> AR(len);
        for (size_t i = 0; i < len; ++i)
            AR[i] = Ri[i] - Rm[i];
        return AR;
    }


    vector<double> computeAAR(const Matrix& AR_matrix)
    {
        if (AR_matrix.empty()) return vector<double>();
        int T = AR_matrix[0].size();
        int M = AR_matrix.size();
        vector<double> AAR(T, 0.0);
        for (int t = 0; t < T; ++t) {
            double sum = 0.0;
            for (int i = 0; i < M; ++i)
                sum += AR_matrix[i][t];
            AAR[t] = sum / M;
        }
        return AAR;
    }


    vector<double> computeCAARFromAAR(const vector<double>& AAR)
    {
        vector<double> CAAR(AAR.size(), 0.0);
        double cumSum = 0.0;
        for (size_t t = 0; t < AAR.size(); ++t) {
            cumSum += AAR[t];
            CAAR[t] = cumSum;
        }
        return CAAR;
    }

    Vector get_benchmark_window(const stock& iwv, const string& ref_date, int N) {
        const String& dates = iwv.getDate();
        const Vector& prices = iwv.getAdjustedClose();

        auto it = lower_bound(dates.begin(), dates.end(), ref_date);
        if (it == dates.end()) return {};

        int t0_idx = (int)distance(dates.begin(), it);
        int start = t0_idx - N;
        int end = t0_idx + N;

        if (start < 0 || end >= (int)prices.size()) {
            cerr << "Error: IWV data insufficient for date " << ref_date << endl;
            return {};
        }

        return Vector(prices.begin() + start, prices.begin() + end + 1);
        }

    void runBootstrap(const map<string, stock>& group,
                      const stock& benchmark,
                      int N,
                      int numSamples,
                      int numIterations,
                      vector<double>& avgAAR,
                      vector<double>& stdAAR,
                      vector<double>& avgCAAR,
                      vector<double>& stdCAAR)
    {
        
        int T = 2*N+1;
        if (T == 0) {
            avgAAR.clear();
            stdAAR.clear();
            avgCAAR.clear();
            stdCAAR.clear();
            return;
        }

        Matrix allAAR(numIterations, vector<double>(T, 0.0));
        Matrix allCAAR(numIterations, vector<double>(T, 0.0));

        for (int iter = 0; iter < numIterations; ++iter) {
            vector<string> sampled = sampleStocks(group, numSamples);
            Matrix AR_matrix;

            for (const string& ticker : sampled) {
                const stock& s = group.at(ticker);
                
                string ref_date = s.getEarningsDate();
                vector<double> benchPrices = get_benchmark_window(benchmark, ref_date, N);
                if (benchPrices.empty()) {
                cerr << "Warning: No benchmark data found for " << ticker << " at " << ref_date << endl;
                continue;
                }
                vector<double> Rm = computeReturns(benchPrices);

                vector<double> prices = s.getAdjustedClose();
                if (prices.size() < 2) continue;
                
                vector<double> Ri = computeReturns(prices);
                
                if ((int)Ri.size() < T) continue;
                
                Ri.resize(T);

                vector<double> AR = computeAbnormal(Ri, Rm);
                AR_matrix.push_back(AR);
            }

            if (AR_matrix.empty()) continue;

            vector<double> AAR = computeAAR(AR_matrix);
            vector<double> CAAR = computeCAARFromAAR(AAR);

            allAAR[iter] = AAR;
            allCAAR[iter] = CAAR;
        }

        avgAAR.assign(T, 0.0);
        stdAAR.assign(T, 0.0);
        avgCAAR.assign(T, 0.0);
        stdCAAR.assign(T, 0.0);

        for (int t = 0; t < T; ++t) {
            double sumAAR = 0.0, sumCAAR = 0.0;
            for (int iter = 0; iter < numIterations; ++iter) {
                sumAAR += allAAR[iter][t];
                sumCAAR += allCAAR[iter][t];
            }
            avgAAR[t] = sumAAR / numIterations;
            avgCAAR[t] = sumCAAR / numIterations;

            double varAAR = 0.0, varCAAR = 0.0;
            for (int iter = 0; iter < numIterations; ++iter) {
                varAAR += (allAAR[iter][t] - avgAAR[t]) * (allAAR[iter][t] - avgAAR[t]);
                varCAAR += (allCAAR[iter][t] - avgCAAR[t]) * (allCAAR[iter][t] - avgCAAR[t]);
            }
            stdAAR[t] = sqrt(varAAR / numIterations);
            stdCAAR[t] = sqrt(varCAAR / numIterations);
        }
    }
}