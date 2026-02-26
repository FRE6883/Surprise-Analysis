#include "stock.h"
#include <fstream>
#include "result.h"
#include "data.h"
#include "group.h"
#include "bootstrap.h"
#include <iostream>
#include <iomanip>
namespace fre{
    using namespace std;
    void plotCAAR(int N, Matrix& beatResults, Matrix& meetResults, Matrix& missResults) {
        if (beatResults[2].empty()) {
            cout << "No results available. Run option 1 first.\n";
            return;
        }

        ofstream fout("caar_data.txt");
        for (int t = 0; t < (int)beatResults[2].size(); ++t) {
            int day = t - N;
            fout << day << " " << beatResults[2][t] << " " << meetResults[2][t] << " " << missResults[2][t] << "\n";
        }
        fout.close();

        ofstream gp("plot_caar.gp");
        gp << "set terminal x11 persist\n";
        gp << "set title 'Cumulative Average Abnormal Returns (CAAR)'\n";
        gp << "set xlabel 'Day Relative to Earnings Announcement'\n";
        gp << "set ylabel 'CAAR'\n";
        gp << "set grid\n";
        gp << "set key outside\n";
        gp << "plot 'caar_data.txt' using 1:2 with lines lw 2 title 'Beat', ";
        gp << "'caar_data.txt' using 1:3 with lines lw 2 title 'Meet', ";
        gp << "'caar_data.txt' using 1:4 with lines lw 2 title 'Miss'\n";
        gp.close();

        system("gnuplot plot_caar.gp");
        cout << "CAAR chart displayed.\n";
    }

    void displayMenu() {
    cout << "\n========== Menu ==========\n";
    cout << "1. Enter N to retrieve 2N+1 days of historical price data for all stocks\n";
    cout << "2. Pull information for one stock\n";
    cout << "3. Show AAR, AAR-STD, CAAR, CAAR-STD for one group\n";
    cout << "4. Show CAAR chart for all groups (gnuplot)\n";
    cout << "5. Exit\n";
    cout << "==========================\n";
    cout << "Enter your choice: ";
    }

    void showGroupResults(const string& groupName, const Matrix& results, int N) {
    if (results[0].empty()) {
        cout << "No results available. Run option 1 first.\n";
        return;
    }
    cout << "\n" << groupName << " Group Results:\n";
    cout << setw(6) << "Day" << setw(15) << "Avg AAR" << setw(15) << "AAR-STD"
         << setw(15) << "Avg CAAR" << setw(15) << "CAAR-STD" << "\n";
    cout << string(66, '-') << "\n";
    for (int t = 0; t < (int)results[0].size(); ++t) {
        int day = t - N;
        cout << setw(6) << day
             << setw(15) << fixed << setprecision(6) << results[0][t]
             << setw(15) << results[1][t]
             << setw(15) << results[2][t]
             << setw(15) << results[3][t] << "\n";
    }
    }

    void Menu(map<string, stock>& stock_map, map<string, stock>& beat, map<string, stock>& meet, map<string, stock>& miss, 
                ResultMatrix& result)
    {
        int N;
        
        stock iwvStock;
        iwvStock.setTicker("IWV");
        stock_map["IWV"] = iwvStock;
        
        int choice = 0;
        while (choice != 5) {
            displayMenu();
            cin >> choice;

            if (cin.fail()) {
                cin.clear();
                cin.ignore(100, '\n');
                cout << "Invalid input.\n";
                continue;
            }

            switch (choice) {
            case 1: {
                cout << "This operation involves downloading data for " << stock_map.size() 
                        << " stocks and running 40 bootstrap iterations. Proceed? (y/n): ";
                char confirm;
                cin >> confirm;
                cout << endl;
                if (tolower(confirm) != 'y') break;

                cout<<"Enter N(must be between 30 and 60):" << endl;
                while (true)
                {
                    cin>>N;

                    if(cin.fail()||N<30||N>60)
                    {
                        cin.clear();
                        cin.ignore(100,'\n');
                        cout<<"Invalid input. Please enter N between 30 and 60:";
                        continue;
                    }

                    break;
                }
                
                fetchData(stock_map, N);
                align_stock_data(stock_map, N);
                if (stock_map.find("IWV") != stock_map.end()) {
                    iwvStock = stock_map["IWV"];
                }

                buildSectorNeutralGroups(stock_map, beat, meet, miss);
                cout << "Groups built: Beat=" << beat.size() << ", Meet=" << meet.size() << ", Miss=" << miss.size() << "\n";

                cout << "\nRunning bootstrap (40 iterations) for each group...\n";

                Vector avgAAR, stdAAR, avgCAAR, stdCAAR;
                string groupname[3] = {"Beat", "Meet", "Miss"};
                for (int i=0;i<3;i++)
                {
                cout << "Processing" << groupname[i] <<"Beat group...\n";
                runBootstrap(beat, iwvStock, N, 30, 40, avgAAR, stdAAR, avgCAAR, stdCAAR);
                result[i][0] = avgAAR;
                result[i][1] = stdAAR;
                result[i][2] = avgCAAR;
                result[i][3] = stdCAAR;
                }
                cout << "Bootstrap complete.\n";
                break;
            }
            case 2: {
                if (iwvStock.getAdjustedClose().empty()){cout << "No results available. Run option 1 first.\n";break;}
                cout << "Enter stock ticker: ";
                string symbol;
                cin >> symbol;
                for (auto & c: symbol) c = toupper(c);
                oneStock(stock_map, symbol);
                break;
            }
            case 3: {
                cout << "Select group (1=Beat, 2=Meet, 3=Miss): ";
                int g;
                cin >> g;
                if (g == 1) showGroupResults("Beat", result[0], N);
                else if (g == 2) showGroupResults("Meet", result[1], N);
                else if (g == 3) showGroupResults("Miss", result[2], N);
                else cout << "Invalid group.\n";
                break;
            }
            case 4: {
                if (iwvStock.getAdjustedClose().empty()){cout << "No results available. Run option 1 first.\n";break;}
                plotCAAR(N, result[0], result[1], result[2]);
                break;
            }
            case 5:
                cout << "Exiting...\n";
                break;
            default:
                cout << "Invalid choice.\n";
            }
        }
    }
}