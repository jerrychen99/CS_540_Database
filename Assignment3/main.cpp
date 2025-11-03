/*
Skeleton code for External storage management
*/

#include <string>
#include <ios>
#include <fstream>
#include <vector>
#include <string>
#include <string.h>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <cmath>
#include "classes.h"
using namespace std;


int main(int argc, char* argv[]) {
    StorageManager manager("EmployeeRelation.dat");
    manager.createFromFile("Employee.csv");

    for (int i = 1; i < argc; i++) {
        int searchId = stoi(argv[i]);
        cout << "Searching for ID: " << searchId << endl;
        manager.findAndPrintEmployee(searchId);
        cout << "------------------------" << endl;
    }

    return 0;
}