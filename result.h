#include "stock.h"
namespace fre{
    void plotCAAR(int N, Matrix& beatResults, Matrix& meetResults, Matrix& missResults);
    void displayMenu();
    void showGroupResults(const string& groupName, const Matrix& results, int N);
    void Menu(map<string, stock>& stock_map, map<string, stock>& beat, map<string, stock>& meet, map<string, stock>& miss,
         ResultMatrix& result);
}