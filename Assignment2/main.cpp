/*
Skeleton code for storage management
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
    // Initialize the Storage Manager Class with the Binary .dat file name we want to create
    StorageManager manager("EmployeeRelation.dat");

    // Assuming the Employee.CSV file is in the same directory, 
    // we want to read from the Employee.csv and write into the new data_file
    manager.createFromFile("Employee.csv");

    // Searching for Employee IDs Using [manager.findAndPrintEmployee(id)]
    int searchId;
    string input;
    cout << "Enter Employee ID to search (or 'q' to quit): ";
    while (cin >> input) {
        if (input == "q")
            break;
        try {
            searchId = stoi(input);
            manager.findAndPrintEmployee(searchId);
        } catch (invalid_argument& e) {
            cout << "Invalid input. Please enter a valid numeric ID." << endl;
        }
        cout << "Enter Employee ID to search (or 'q' to quit): ";
    }

    return 0;
}