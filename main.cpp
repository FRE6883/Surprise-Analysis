#include <iostream>
#include <map>
#include <iomanip>
#include <fstream>
#include "stock.h"
#include "data.h"
#include "group.h"
#include "bootstrap.h"
#include "result.h"
using namespace fre;
using namespace std;

int main() {
    map<string, stock> stock_map;
    map<string, stock> beat;
    map<string, stock> meet;
    map<string, stock> miss;

    stock benchmarkIWV;
    ResultMatrix result(3);
    Matrix beatResults(4, Vector(0));
    Matrix meetResults(4, Vector(0));
    Matrix missResults(4, Vector(0));
    result[0] = beatResults;
    result[1] = meetResults;
    result[2] = missResults;
    loadEarnings(stock_map);
    cout << "Loaded earnings for " << stock_map.size() << " tickers.\n";

    loadSectors(stock_map);
    cout << "Loaded sector information.\n";
    try
    {
        Menu(stock_map,beat, meet, miss, result);
    }
    catch (const exception& ex) {
        cerr << "Exception: " << ex.what() << endl;
        return -1;
    }
    return 0;
}