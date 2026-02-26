#include <stdio.h>
#include <stdlib.h>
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
#include <stdexcept>

#include "stock.h"
#include "data.h"


using namespace std;
const char* russell3000SymbolFile = "Russell3000EarningsAnnouncements.csv";
const char* sectorFile = "iShares-Russell-3000-ETF_fund.csv";

namespace fre{

    void loadEarnings(map<string, stock> &stock_map){
        ifstream fin(russell3000SymbolFile, ios::in);
        if (!fin.is_open()) {
            cerr << "Failed to open earnings file: " << russell3000SymbolFile << endl;
            return;
        }

        string line;
        if (!getline(fin, line)) return;
        string ticker, earningsDate, periodEnding, estimatedEarnings, reportedEarnings, surpriseEarnings, surprisePercent;

        while (getline(fin, line))
        {
            if (line.empty()) continue;
            stringstream ss(line);
            getline(ss, ticker, ',');
            getline(ss, earningsDate, ',');
            getline(ss, periodEnding, ',');
            getline(ss, estimatedEarnings, ',');
            getline(ss, reportedEarnings, ',');
            getline(ss, surpriseEarnings, ',');
            getline(ss, surprisePercent, ',');

            if (ticker.empty()) continue;

            stock temp_stock;
            temp_stock.setTicker(ticker);
            temp_stock.setEarningsDate(earningsDate);
            temp_stock.setPeriodEnding(periodEnding);
            temp_stock.setEstimatedEarnings(stod(estimatedEarnings));
            temp_stock.setReportedEarnings(stod(reportedEarnings));
            temp_stock.setSurpriseEarnings(stod(surpriseEarnings));
            temp_stock.setSurprisePercent(stod(surprisePercent));

            stock_map[ticker] = temp_stock;
        }
    }

    string read_api_token(const string& filename) {
        ifstream fin(filename);
        string token;
        if (fin.is_open()) {
            getline(fin, token);
            fin.close();
        } else {
            throw runtime_error("Failed to open API token file: " + filename);
        }
        return token;
    }

    void write_stock_data(stringstream &sData, stock *ticker){
        String Date;
        Vector openPrice;
        Vector highPrice;
        Vector lowPrice;
        Vector closePrice;
        Vector adjustedClose;
        Vector volume;

        string sDate,sAdjClose;
        string line;

        while(getline(sData, line)) {
            unsigned long long dash = line.find('-');
            if (dash != std::string::npos)
            {
                stringstream ss(line);
                getline(ss, sDate, ',');
                Date.push_back(sDate);

                ss.ignore(numeric_limits<streamsize>::max(),',');
                ss.ignore(numeric_limits<streamsize>::max(), ',');
                ss.ignore(numeric_limits<streamsize>::max(), ',');
                ss.ignore(numeric_limits<streamsize>::max(), ',');


                getline(ss, sAdjClose, ','); 
                adjustedClose.push_back(stod(sAdjClose));


                
            }
        }  
        ticker->setDate(Date);
        ticker->setAdjustedClose(adjustedClose);
        
    }

    void* myrealloc(void* ptr, size_t size)
	{
		if (ptr)
			return realloc(ptr, size);
		else
			return malloc(size);
	}

    int write_data2(void* ptr, size_t size, size_t nmemb, void* data)
	{
		size_t realsize = size * nmemb;
		struct MemoryStruct* mem = (struct MemoryStruct*)data;
		mem->memory = (char*)myrealloc(mem->memory, mem->size + realsize + 1);
		if (mem->memory) {
			memcpy(&(mem->memory[mem->size]), ptr, realsize);
			mem->size += realsize;
			mem->memory[mem->size] = 0;
		}
		return realsize;
	}

    string add_days(const string& date, int days)
    {
        tm t={};
        stringstream ss(date);
        ss>>get_time(&t,"%Y-%m-%d");
        time_t time_value=mktime(&t);

        time_value += days*24*3600;

        tm* tm_ptr=localtime(&time_value);
        char buf[11];
        strftime(buf,sizeof(buf),"%Y-%m-%d",tm_ptr);
        return string(buf);

    }
    void align_stock_data(map<string, stock>& stock_map, int N) {
    vector<string> to_remove;
    

    for (auto& entry : stock_map) {
        if (entry.first == "IWV") continue;
        stock& s = entry.second;
        const auto& dates = s.getDate();
        const auto& prices = s.getAdjustedClose();
        string e_date = s.getEarningsDate();

        if (dates.empty() || e_date.empty()) {
            to_remove.push_back(entry.first);
            continue;
        }

        auto it = lower_bound(dates.begin(), dates.end(), e_date);
        if (it == dates.end()) {
            to_remove.push_back(entry.first);
            continue;
        }

        int t0_idx = distance(dates.begin(), it);
        int start = t0_idx - N;
        int end = t0_idx + N;

        if (start < 0 || end >= (int)dates.size()) {
            to_remove.push_back(entry.first);
            continue;
        }

        vector<string> new_dates(dates.begin() + start, dates.begin() + end + 1);
        vector<double> new_prices(prices.begin() + start, prices.begin() + end + 1);

        s.setDate(new_dates);
        s.setAdjustedClose(new_prices);
    }

    for (const auto& ticker : to_remove) {
        stock_map.erase(ticker);
    }
    }

    //Remember that function fetchData should be used after function loadEarnings, since the stock_map passed into the function fetchData should not be empty.
    void fetchData(map<string, stock> &stock_map, int N){

        cout<<"\nRetrieving "<<(2*N+1)<<" days of historical data around earnings date...\n";

        CURL* handle;
        CURLcode status;
        curl_global_init(CURL_GLOBAL_ALL);
        handle = curl_easy_init();

        const string api_token_file = "api_token.txt"; // Place API key in this file
        // Read API token from file
        string api_token = read_api_token(api_token_file);

        if (!handle){
            throw runtime_error("Curl initialization failed.");
        }

        string base_url = "https://eodhistoricaldata.com/api/eod/";

        int total=stock_map.size();
        int count=0;
        int printed=5;

        auto showProgress=[&](int current,int total){
            int barWidth=40;
            float progress=float(current)/total;
            int pos=barWidth*progress;

            cout<<"\r[";
            for (int i=0;i<barWidth;++i)
            {
                if (i<pos) cout<<"#";
                else cout<<"-";
            }
            cout<<"]"<<setw(3)<<int(progress*100.0)<<"%("<<current<<"/"<<total<<")";
            cout.flush();
        };
        

        for(auto &entry:stock_map){
            count++;
            showProgress(count,total);

            string symbol=entry.first;
            stock *ticker=&entry.second;

            if(ticker->getEarningsDate().empty() && symbol != "IWV")
				{
					continue;
				}

            
            struct MemoryStruct data;
            data.memory = NULL;
            data.size = 0;
            int days_buffer = 40;
            string start_date, end_date; 
            if (symbol == "IWV")
            {
                start_date = "2024-11-01";
                end_date = "2025-11-30";
            }
            else
            {
                start_date=add_days(ticker->getEarningsDate(),-N-days_buffer);
                end_date=add_days(ticker->getEarningsDate(),N+days_buffer);
            }

            string url_request = base_url + symbol + ".US?" + "from=" + start_date + "&to=" + end_date + "&api_token=" + api_token + "&period=d";
            curl_easy_setopt(handle, CURLOPT_URL, url_request.c_str());
            curl_easy_setopt(handle, CURLOPT_USERAGENT, "Mozilla/5.0");
            curl_easy_setopt(handle, CURLOPT_SSL_VERIFYPEER, 0);
            curl_easy_setopt(handle, CURLOPT_SSL_VERIFYHOST, 0);
            curl_easy_setopt(handle, CURLOPT_WRITEFUNCTION, write_data2);
            curl_easy_setopt(handle, CURLOPT_WRITEDATA, (void*)&data);

            
            status = curl_easy_perform(handle);

            if (status != CURLE_OK) {
                free(data.memory);
                throw runtime_error(string("curl_easy_perform() failed: ") + curl_easy_strerror(status));
            }

            stringstream sData;
            sData.str(data.memory);
            write_stock_data(sData, ticker);

            if(printed<5)
            {
                cout<<"\n"<<symbol<<"\n";
                auto dates=ticker->getDate();
                auto adj=ticker->getAdjustedClose();

                for(size_t i=0;i<dates.size();++i)
                {
                    cout<<dates[i]<<":"<<adj[i]<<"\n";
                }

                printed++;
            }
            free(data.memory);
    }
        cout<<"\n\nLoading complete!\n";
        curl_easy_cleanup(handle);
        curl_global_cleanup();
    }

    void loadSectors(map<string, stock>& stock_map){
        ifstream fin(sectorFile, ios::in);
		if (!fin.is_open()) {
            cerr << "Failed to open sector file: " << sectorFile << endl;
            return;
        }

        string line;
        if (!getline(fin, line)) {
            return;
        }

        while (getline(fin, line)) {
            if (line.empty()) continue;

            stringstream ss(line);
            string ticker, name, sector;

            if (!getline(ss, ticker, ',')) continue;
            if (!getline(ss, name,   ',')) continue;
            if (!getline(ss, sector, ',')) continue;

            if (ticker.empty()) continue;

            auto it = stock_map.find(ticker);
            if (it != stock_map.end()) {
                it->second.setSector(sector);
            }
        }
    }


    void oneStock(map<string,stock>& stock_map,string symbol)
    {
        if (stock_map.find(symbol)==stock_map.end())
        {
            cout<<"Error:"<<symbol<<"not found in stock_map.\n";
            return;
        }

        stock &ticker=stock_map[symbol];

        auto dates=ticker.getDate();
        auto adj=ticker.getAdjustedClose();

        cout<<"------Daily Adjusted Closing Prices-----\n";
        for (size_t i=0;i<dates.size();++i)
            cout<<dates[i]<<":"<<adj[i]<<"\n";
        cout<<"\n";

        cout<<"------Cumulative Daily Returns-----\n";
        if(adj.size()>0){
            double P0=adj[0];
            for (size_t i=0;i<adj.size();++i)
            {
                double ret=adj[i]/P0-1;
                cout<<dates[i]<<":"<<ret<<"\n";
            }
        
        }

        cout<<"Group:"<<ticker.getGroup()<<"\n";

        cout<<"Earnings Announcement Date:"<<ticker.getEarningsDate()<<"\n";
        cout<<"Period Ending:"<<ticker.getPeriodEnding()<<"\n";
        cout<<"Estimated Earnings:"<<ticker.getEstimatedEarnings()<<"\n";
        cout<<"Reported Earnings:"<<ticker.getReportedEarnings()<<"\n";
        cout<<"Surprise Earnings:"<<ticker.getSurpriseEarnings()<<"\n";
        cout<<"Surprise Percent:"<<ticker.getSurprisePercent()<<"\n";
    }
}

