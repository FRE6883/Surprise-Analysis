#pragma once

#include <stdio.h>
#include <cstring>
#include <string> 
#include <iostream>
#include <sstream>  
#include <vector>
#include <locale>
#include <iomanip>
#include <fstream>
#include <curl/curl.h>
#include <map>
#include <limits>
#include "stock.h"

namespace fre
{
    struct MemoryStruct 
    {
    	char* memory;
    	size_t size;
    };

    void loadEarnings(map<string, stock> &stock_map);
    void fetchData(map<string, stock> &stock_map, int N);
    void loadSectors(map<string, stock>& stock_map);
    void oneStock(map<string,stock>& stock_map,string symbol);
    void align_stock_data(map<string, stock>& stock_map, int N);
}