/* This is a skeleton code for two-pass multi-way sorting. You can make modifications as long as you meet 
   all question requirements. You are also free to change the return type and arguments as needed. */
#include <bits/stdc++.h>
#include "record_class4.h"

using namespace std;

#define buffer_size 250 //defines how many pages are available in the Main Memory 

Records buffers[buffer_size]; 

//Function for PASS 1
int Sort_Buffer(string empin){
    int runCount = 0;
    fstream csvFile(empin);
    if (!csvFile) {
        cerr << "Error: Unable to open CSV file: " << empin << endl;
        return 0;
    }
    Records record;
    while (true) {
        int recordCount = 0;
        for (; recordCount < buffer_size; recordCount++) {
            record = Grab_Emp_Record(csvFile);
            if (record.no_values == -1) {
                break;
            }
            buffers[recordCount] = record;
        }
        if (recordCount == 0) {
            break;
        }
        sort(buffers, buffers + recordCount, [](const Records &a, const Records &b) {
            return a.emp_record.id < b.emp_record.id;
        });

        runCount++;
        string runFileName = "Run_" + to_string(runCount) + ".csv";
        ofstream tempFile(runFileName);
        if (!tempFile) {
            cerr << "Error: Unable to create temporary file: " << runFileName << endl;
            return 0;
        }

        for (const auto &rec : buffers) {
            tempFile << rec.emp_record.id << "," 
                     << rec.emp_record.name << "," 
                     << rec.emp_record.bio << "," 
                     << rec.emp_record.manager_id << "\n";
        }
        tempFile.close();
    }

    csvFile.close();
    return runCount;
}

struct Compare {
    bool operator()(const pair<Records, int>& a, const pair<Records, int>& b) {
        return a.first.emp_record.id > b.first.emp_record.id;
    }
};

void PrintSorted(Records record, ofstream &file){

    file << record.emp_record.id << "," 
         << record.emp_record.name << "," 
         << record.emp_record.bio << "," 
         << record.emp_record.manager_id << "\n";

    return;
}

//Function for PASS 2
void Merge_Runs(int run){
    vector<fstream> runFiles(run);
    priority_queue<pair<Records, int>, vector<pair<Records, int>>, Compare> minHeap;
    ofstream outputFile("EmpSorted.csv", ios::out);
    if (!outputFile) {
        cerr << "Error: Unable to create Sorted_Output.csv" << endl;
        return;
    }

    for (int i = 0; i < run; i++) {
        string runFileName = "Run_" + to_string(i + 1) + ".csv";
        runFiles[i].open(runFileName, ios::in);
        if (!runFiles[i]) {
            cerr << "Error: Unable to open " << runFileName << endl;
            return;
        }

        Records record = Grab_Emp_Record(runFiles[i]);
        if (record.no_values != -1) {
            minHeap.push({record, i});
        }
    }

    while (!minHeap.empty()) {
        auto smallest = minHeap.top();
        minHeap.pop();

        Records record = smallest.first;
        int fileIndex = smallest.second;

        PrintSorted(record, outputFile);

        Records nextRecord = Grab_Emp_Record(runFiles[fileIndex]);
        if (nextRecord.no_values != -1) {
            minHeap.push({nextRecord, fileIndex});
        }
    }

    for (int i = 0; i < run; i++) {
        runFiles[i].close();
    }
    outputFile.close();

    return;
}

int main() {
    int countRun = 0;
    fstream empin;     //Open file streams to read and write the Employee_p1.csv

    empin.open("Employee_p1.csv", ios::in);  //Opening out the Employee_p1.csv that we want to sort

    countRun = Sort_Buffer("Employee_p1.csv");

    Merge_Runs(countRun);

    for (int i = 1; i <= countRun; i++) {
        string fileName = "Run_" + to_string(i) + ".csv";
        remove(fileName.c_str());
    }

    return 0;
}
