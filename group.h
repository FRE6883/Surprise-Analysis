#pragma once

#include <map>
#include <vector>
#include <string>
#include "stock.h"

using namespace std;

namespace fre
{
    void buildSectorNeutralGroups(map<string, stock>& stock_map,map<string,stock>& beat, map<string,stock>& meet, map<string,stock>& miss);
}
