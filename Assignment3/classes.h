/*** This is just a Skeleton/Starter Code for the External Storage Assignment. This is by no means absolute, in terms of assignment approach/ used functions, etc. ***/
/*** You may modify any part of the code, as long as you stick to the assignments requirements we do not have any issue ***/

// Include necessary standard library headers
#include <string>
#include <vector>
#include <iostream>
#include <sstream>
#include <bitset>
#include <fstream>
using namespace std; // Include the standard namespace

class Record {
public:
    int id, manager_id; // Employee ID and their manager's ID
    std::string bio, name; // Fixed length string to store employee name and biography

    Record(vector<std::string> &fields) {
        id = stoi(fields[0]);
        name = fields[1];
        bio = fields[2];
        manager_id = stoi(fields[3]);
    }

    // You may use this for debugging / showing the record to standard output. 
    void print() const {
        cout << "\tID: " << id << "\n";
        cout << "\tNAME: " << name << "\n";
        cout << "\tBIO: " << bio << "\n";
        cout << "\tMANAGER_ID: " << manager_id << "\n";
    }

    // Function to get the size of the record
    int get_size() const {
        return sizeof(id) + sizeof(manager_id) + sizeof(int) + name.size() + sizeof(int) + bio.size(); 
    }

    // Serialize the record into a binary format
    string serialize() const {
        ostringstream oss;
        oss.write(reinterpret_cast<const char*>(&id), sizeof(id));
        oss.write(reinterpret_cast<const char*>(&manager_id), sizeof(manager_id));
        int name_len = name.size();
        int bio_len = bio.size();
        oss.write(reinterpret_cast<const char*>(&name_len), sizeof(name_len));
        oss.write(name.c_str(), name.size());
        oss.write(reinterpret_cast<const char*>(&bio_len), sizeof(bio_len));
        oss.write(bio.c_str(), bio.size());
        return oss.str();
    }
    static Record deserialize(const char* data, int& offset) {
        vector<string> fields(4);
        int id, manager_id, name_len, bio_len;

        memcpy(&id, data + offset, sizeof(id));
        offset += sizeof(id);
        memcpy(&manager_id, data + offset, sizeof(manager_id));
        offset += sizeof(manager_id);
        memcpy(&name_len, data + offset, sizeof(name_len));
        offset += sizeof(name_len);

        fields[0] = to_string(id);
        fields[1] = string(data + offset, name_len);
        offset += name_len;

        memcpy(&bio_len, data + offset, sizeof(bio_len));
        offset += sizeof(bio_len);
        fields[2] = string(data + offset, bio_len);
        offset += bio_len;

        fields[3] = to_string(manager_id);

        return Record(fields);
    }
};

class page {
public:
    vector<Record> records;
    vector<pair<int, int>> slot_directory;
    int cur_size = 0; // Current size of the page

    // Function to insert a record into the page
    bool insert_record_into_page(const Record& r) {
        int record_size = r.get_size();
        int slot_size = sizeof(int) * 2;
        if (cur_size + record_size + slot_size > 4096) {
            return false;
        } else {
            int offset = cur_size;
            records.push_back(r);
            cur_size += record_size;
            slot_directory.push_back({offset, record_size});
            return true;
        }
    }

    // Function to write the page to a binary file
    void write_into_data_file(ostream& out) const {
        char page_data[4096] = {0};
        int offset = 0;

        for (const auto& record : records) {
            string serialized = record.serialize();
            memcpy(page_data + offset, serialized.c_str(), serialized.size());
            offset += serialized.size();
        }

        int slot_directory_offset = 4096 - (slot_directory.size() * sizeof(int) * 2);
        for (const auto& slot : slot_directory) {
            memcpy(page_data + slot_directory_offset, &slot.first, sizeof(int));
            slot_directory_offset += sizeof(int);
            memcpy(page_data + slot_directory_offset, &slot.second, sizeof(int));
            slot_directory_offset += sizeof(int);
        }

        // Write the number of records at the end of the page
        int num_records = records.size();
        memcpy(page_data + 4092, &num_records, sizeof(int));

        out.write(page_data, sizeof(page_data));
    }

    bool read_from_data_file(istream& in) {
        char page_data[4096] = {0};
        in.read(page_data, 4096);

        if (in.gcount() == 4096) {
            int num_records;
            memcpy(&num_records, page_data + 4092, sizeof(int));

            slot_directory.clear();
            records.clear();

            int slot_directory_offset = 4096 - (num_records * sizeof(int) * 2);
            for (int i = 0; i < num_records; i++) {
                int offset, size;
                memcpy(&offset, page_data + slot_directory_offset, sizeof(int));
                slot_directory_offset += sizeof(int);
                memcpy(&size, page_data + slot_directory_offset, sizeof(int));
                slot_directory_offset += sizeof(int);
                slot_directory.push_back({offset, size});
            }

            for (const auto& slot : slot_directory) {
                int offset = slot.first;
                records.push_back(Record::deserialize(page_data, offset));
            }

            return true;
        }
        return false;
    }

};

class StorageManager {
public:
    string filename;
    fstream data_file;

    StorageManager(const string& filename) : filename(filename) {
        data_file.open(filename, ios::binary | ios::out | ios::in | ios::trunc);
        if (!data_file.is_open()) {
            cerr << "Failed to open data file: " << filename << endl;
            exit(EXIT_FAILURE);
        }
    }

    ~StorageManager() {
        if (data_file.is_open()) {
            data_file.close();
        }
    }

    void createFromFile(const string& csvFilename) {
        ifstream csvFile(csvFilename);
        string line;
        page current_page;

        while (getline(csvFile, line)) {
            stringstream ss(line);
            vector<string> fields;
            string item;

            while (getline(ss, item, ',')) {
                fields.push_back(item);
            }

            Record record(fields);

            if (!current_page.insert_record_into_page(record)) {
                current_page.write_into_data_file(data_file);
                current_page = page();
                current_page.insert_record_into_page(record);
            }
        }

        if (!current_page.records.empty()) {
            current_page.write_into_data_file(data_file);
        }

        data_file.flush();
        csvFile.close();
    }

    void findAndPrintEmployee(int searchId) {
        data_file.clear();
        data_file.seekg(0, ios::beg);
        page current_page;
        bool found = false;
        int page_number = 0;

        while (current_page.read_from_data_file(data_file)) {
            page_number++;
            for (const auto& record : current_page.records) {
                if (record.id == searchId) {
                    cout << "Found record in page " << page_number << ":" << endl;
                    record.print();
                    found = true;
                    return;
                }
            }
            data_file.clear();
        }

        if (!found) {
            cout << "Record with ID " << searchId << " not found." << endl;
        }
    }
};