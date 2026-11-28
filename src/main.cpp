#include <iostream>
#include "CampusCompass.h"

using namespace std;

int main() {
    CampusCompass compass;
    compass.ParseCSV("data/edges.csv", "data/classes.csv");

    string line;
    getline(cin, line);
    int no_of_lines = stoi(line);
    string command;
    for (int i = 0; i < no_of_lines; i++) {
        getline(cin, command);
        compass.ParseCommand(command);
    }
    return 0;
}
