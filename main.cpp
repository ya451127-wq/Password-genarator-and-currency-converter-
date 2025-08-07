#include <iostream>
#include <string>
#include <fstream>
#include <sstream>
#include <curl/curl.h>
#include "json.hpp" 

using namespace std;
using json = nlohmann::json;

#define RESET   "\033[0m"
#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define YELLOW  "\033[33m"
#define CYAN    "\033[36m"

string logFile = "conversion_log.txt";

size_t WriteCallback(void* contents, size_t size, size_t nmemb, string* output) {
    output->append((char*)contents, size * nmemb);
    return size * nmemb;
}

bool convertCurrency(const string& from, const string& to, double amount, const string& API_KEY) {
    CURL* curl;
    CURLcode res;
    string readBuffer;

    string url = "https://v6.exchangerate-api.com/v6/" + API_KEY + "/pair/" + from + "/" + to;

    curl = curl_easy_init();
    if (curl) {
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);

        res = curl_easy_perform(curl);
        curl_easy_cleanup(curl);

        if (res != CURLE_OK) {
            cout << RED << "❌ CURL error: " << curl_easy_strerror(res) << RESET << endl;
            return false;
        }

        try {
            json response = json::parse(readBuffer);
            if (response["result"] == "success") {
                double rate = response["conversion_rate"];
                double converted = amount * rate;

                cout << GREEN << "\n" << amount << " " << from << " = " << converted << " " << to << RESET << endl;

                ofstream log(logFile, ios::app);
                log << from << " -> " << to << " | " << amount << " " << from << " = " << converted << " " << to << endl;
                return true;
            } else {
                cout << RED << "❌ Error fetching exchange rate: " << response.dump() << RESET << endl;
                return false;
            }
        } catch (...) {
            cout << RED << "❌ Failed to parse API response." << RESET << endl;
            return false;
        }
    }
    return false;
}

string getAPIKey() {
    ifstream keyFile("apikey.txt");
    string key;
    if (keyFile) {
        getline(keyFile, key);
        cout << GREEN << "✅ API Key loaded from file.\n" << RESET;
    } else {
        cout << YELLOW << "🔐 Enter your ExchangeRate API key: " << RESET;
        cin >> key;
        ofstream outKey("apikey.txt");
        outKey << key;
        cout << GREEN << "💾 API Key saved to apikey.txt\n" << RESET;
    }
    return key;
}

void viewLogs() {
    ifstream log(logFile);
    if (!log) {
        cout << YELLOW << "⚠️ No logs found yet.\n" << RESET;
        return;
    }

    cout << CYAN << "\n📄 Conversion History:\n" << RESET;
    string line;
    while (getline(log, line)) {
        cout << line << endl;
    }
    log.close();
}

int main() {
    string API_KEY = getAPIKey();

    cout << CYAN << "==============================\n";
    cout << "   Real-Time Currency Converter\n";
    cout << "==============================\n" << RESET;

    while (true) {
        cout << YELLOW << "\n💱 Menu:\n"
             << "1. Convert Currency\n"
             << "2. View Conversion Logs\n"
             << "3. Exit\n"
             << "Choose an option (1-3): " << RESET;

        string choice;
        cin >> choice;

        if (choice == "1") {
            cout << CYAN << "\nCommon Currency Codes:\n"
                 << "USD - US Dollar\nINR - Indian Rupee\nEUR - Euro\nJPY - Japanese Yen\n"
                 << "GBP - British Pound\nAUD - Australian Dollar\nCAD - Canadian Dollar\n"
                 << "SGD - Singapore Dollar\nZAR - South African Rand\nCNY - Chinese Yuan\n" << RESET;

            string from, to;
            double amount;
            cout << YELLOW << "Enter FROM currency code: " << RESET;
            cin >> from;
            cout << YELLOW << "Enter TO currency code: " << RESET;
            cin >> to;
            cout << YELLOW << "Enter amount to convert: " << RESET;
            cin >> amount;

            convertCurrency(from, to, amount, API_KEY);

        } else if (choice == "2") {
            viewLogs();
        } else if (choice == "3") {
            cout << GREEN << "👋 Exiting. Thank you!\n" << RESET;
            break;
        } else {
            cout << RED << "❌ Invalid option. Try again.\n" << RESET;
        }
    }

    return 0;
}
