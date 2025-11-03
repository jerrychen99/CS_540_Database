/* This is a skeleton code for Optimized sort-merge join, you can make modifications as long as you meet 
   all question requirements*/  
#include <bits/stdc++.h>
#include "record_class5.h"
using namespace std;

#define buffer_size 500 //defines how many pages are available in the Main Memory 

Records buffers[buffer_size]; 

// Function to create runs for Employee and Dept
int Sort_Buffer(string fileIn){
    int runCount = 0;
    fstream csvFile(fileIn);
    if (!csvFile) {
        cerr << "Error: Unable to open CSV file: " << fileIn << endl;
        return 0;
    }
    Records record;
    while (true) {
        int recordCount = 0;
        if (fileIn == "Dept_p2.csv") {
            for (; recordCount < buffer_size; recordCount++) {
                record = Grab_Dept_Record(csvFile);
                if (record.no_values == -1) {
                    break;
                }
                buffers[recordCount] = record;
            }
            if (recordCount == 0) {
                break;
            }
            sort(buffers, buffers + recordCount, [](const Records &a, const Records &b) {
                return a.dept_record.manager_id < b.dept_record.manager_id;
            });
    
            runCount++;
            string runFileName = "DeptRun_" + to_string(runCount) + ".csv";
            ofstream tempFile(runFileName);
            if (!tempFile) {
                cerr << "Error: Unable to create temporary file: " << runFileName << endl;
                return 0;
            }
    
            for (const auto &rec : buffers) {
                tempFile << rec.dept_record.did << "," 
                         << rec.dept_record.dname << "," 
                         << rec.dept_record.manager_id << "\n";
            }

            tempFile.close();
        } else if (fileIn == "Employee_p2.csv") {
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
            string runFileName = "EmpRun_" + to_string(runCount) + ".csv";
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
    }

    csvFile.close();
    return runCount;
}

void PrintJoin(ofstream &joinFile, Records &empRecord, Records &deptRecord) {
    joinFile << empRecord.emp_record.id << "," 
             << empRecord.emp_record.name << ","
             << empRecord.emp_record.bio << ","
             << empRecord.emp_record.manager_id << ","
             << deptRecord.dept_record.did << ","
             << deptRecord.dept_record.dname << ","
             << deptRecord.dept_record.manager_id << "\n";
}

struct CompareEmpRecords {
    bool operator()(const pair<Records, int>& a, const pair<Records, int>& b) const {
        return a.first.emp_record.id > b.first.emp_record.id;
    }
};

// Function to merge sorted runs of Employee and Dept at the same time using main memory
void Merge_Join_Runs(int Erun, int Drun) {
    priority_queue<pair<Records, int>, vector<pair<Records, int>>, CompareEmpRecords> empPQ;

    vector<fstream> empFiles(Erun);
    vector<fstream> deptFiles(Drun);

    ofstream joinFile("Join.csv");
    if (!joinFile) {
        cerr << "Error: Unable to create Join.csv file." << endl;
        return;
    }

    unordered_map<int, vector<Records>> deptBuffer;

    for (int i = 0; i < Drun; i++) {
        string filename = "DeptRun_" + to_string(i + 1) + ".csv";
        deptFiles[i].open(filename, ios::in);
        while (true) {
            Records deptRecord = Grab_Dept_Record(deptFiles[i]);
            if (deptRecord.no_values == -1) break;
            deptBuffer[deptRecord.dept_record.manager_id].push_back(deptRecord);
        }
        deptFiles[i].close();
    }

    for (int i = 0; i < Erun; i++) {
        string filename = "EmpRun_" + to_string(i + 1) + ".csv";
        empFiles[i].open(filename, ios::in);
        if (empFiles[i]) {
            Records empRecord = Grab_Emp_Record(empFiles[i]);
            if (empRecord.no_values != -1) {
                empPQ.push({empRecord, i});
            }
        }
    }

    while (!empPQ.empty()) {
        Records empRecord = empPQ.top().first;
        int empRunIndex = empPQ.top().second;
        empPQ.pop();

        if (deptBuffer.find(empRecord.emp_record.id) != deptBuffer.end()) {
            for (auto &deptRecord : deptBuffer[empRecord.emp_record.id]) {
                PrintJoin(joinFile, empRecord, deptRecord);
            }
        }

        Records newEmp = Grab_Emp_Record(empFiles[empRunIndex]);
        if (newEmp.no_values != -1) {
            empPQ.push({newEmp, empRunIndex});
        }
    }

    for (int i = 0; i < Erun; i++) empFiles[i].close();
    joinFile.close();
}





int main() {
    int empRuns = 0;
    int deptRuns = 0;
    fstream empin; //Open file streams to read and write Employee_p2.csv
    fstream deptin; //Open file streams to read and write Dept_p2.csv

    empin.open("Employee_p2.csv", ios::in);
    deptin.open("Dept_p2.csv", ios::in);
   
    fstream joinout;
    joinout.open("Join.csv", ios::out | ios::app); //Creating the Join.csv file where we will store our joined results
    
    empRuns = Sort_Buffer("Employee_p2.csv");
    deptRuns = Sort_Buffer("Dept_p2.csv");

    Merge_Join_Runs(empRuns, deptRuns);

    for (int i = 1; i <= empRuns; i++) {
        string fileName = "EmpRun_" + to_string(i) + ".csv";
        remove(fileName.c_str());
    }
    for (int i = 1; i <= deptRuns; i++) {
        string fileName = "DeptRun_" + to_string(i) + ".csv";
        remove(fileName.c_str());
    }

    return 0;
}