#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>
#include <unordered_map>
#include <cstring>
#include <cmath>

using namespace std;

class Record
{
public:
    int id, manager_id; // Employee ID and their manager's ID
    string bio, name;   // Fixed length string to store employee name and biography

    Record(vector<string> &fields) {
        id = stoi(fields[0]);
        name = fields[1];
        bio = fields[2];
        manager_id = stoi(fields[3]);
    }

    // Function to get the size of the record
    int get_size() {
        // sizeof(int) is for name/bio size() in serialize function
        return sizeof(id) + sizeof(manager_id) + sizeof(int) + name.size() + sizeof(int) + bio.size();
    }

    // Function to serialize the record for writing to file
    string serialize() const {
        ostringstream oss;
        oss.write(reinterpret_cast<const char *>(&id), sizeof(id));
        oss.write(reinterpret_cast<const char *>(&manager_id), sizeof(manager_id));
        int name_len = name.size();
        int bio_len = bio.size();
        oss.write(reinterpret_cast<const char *>(&name_len), sizeof(name_len));
        oss.write(name.c_str(), name.size());
        oss.write(reinterpret_cast<const char *>(&bio_len), sizeof(bio_len));
        oss.write(bio.c_str(), bio.size());
        return oss.str();
    }

    void print() const {
        cout << "\tID: " << id << "\n";
        cout << "\tNAME: " << name << "\n";
        cout << "\tBIO: " << bio << "\n";
        cout << "\tMANAGER_ID: " << manager_id << "\n";
    }
};

class Page {
public:
    vector<Record> records;                // Data_Area containing the records
    vector<pair<int, int>> slot_directory; // Slot directory containing offset and size of each record
    int cur_size = 0;                      // Current size of the page including the overflow page pointer. if you also write the length of slot directory change it accordingly.
    int overflowPointerIndex;              // Initially set to -1, indicating the page has no overflow page.
                                           // Update it to the position of the overflow page when one is created.

    // Constructor
    Page() : overflowPointerIndex(-1) {}

    // Function to insert a record into the page
    bool insert_record_into_page(Record r) {
        int record_size = r.get_size();
        int slot_size = sizeof(int) * 2;
        int slot_directory_size = slot_directory.size() * slot_size;
        int overflow_pointer_size = sizeof(int);
        if (cur_size + record_size + slot_size + slot_directory_size + overflow_pointer_size > 4096) {                 // Check if page size limit exceeded, considering slot directory size
            return false; // Cannot insert the record into this page
        } else {
            records.push_back(r);
            slot_directory.push_back({cur_size, record_size}); // Update slot directory
            cur_size += record_size;                          
            return true;
        }
    }

    // Function to write the page to a binary output stream.
    void write_into_data_file(ostream &out) const {
        char page_data[4096] = {0}; // Buffer to hold page data
        int offset = 0;

        // Write records into page_data buffer
        for (const auto &record : records) {
            string serialized = record.serialize();
            memcpy(page_data + offset, serialized.c_str(), serialized.size());
            offset += serialized.size();
        }

        // TODO:
        //  - Write slot_directory in reverse order into page_data buffer.
        //  You should write the first entry of the slot_directory, which have the info about the first record at the bottom of the page, before overflowPointerIndex.
        int reverse_offset = 4084;
        for (const auto &slots : slot_directory) { // Write the slot-directory information into page_data. You'll use slot-directory to retrieve record(s).
            memcpy(page_data + reverse_offset, &slots.first, sizeof(slots.first));
            reverse_offset -= sizeof(slots.first);
            memcpy(page_data + reverse_offset, &slots.second, sizeof(slots.second));
            reverse_offset -= sizeof(slots.second);
        }

        //  - Write overflowPointerIndex into page_data buffer.
        memcpy(page_data + 4092, &overflowPointerIndex, sizeof(int));

        int slot_directory_size = slot_directory.size();
        memcpy(page_data + 4088, &slot_directory_size, sizeof(int));
        // Write the page_data buffer to the output stream
        out.write(page_data, sizeof(page_data));
    }

    // Function to read a page from a binary input stream
    bool read_from_data_file(istream &in)
    {
        char page_data[4096] = {0}; // Buffer to hold page data
        in.read(page_data, 4096);   // Read data from input stream

        streamsize bytes_read = in.gcount();
        if (bytes_read == 4096) {
            int slot_directory_size;
            memcpy(&overflowPointerIndex, page_data + 4092, sizeof(int));
            memcpy(&slot_directory_size, page_data + 4088, sizeof(int));
            int offset = 4084;
            for (int i = 0; i < slot_directory_size; i++) {
                int first, second;
                memcpy(&first, page_data + offset, sizeof(int));
                offset -= 4;
                memcpy(&second, page_data + offset, sizeof(int));
                offset -= 4;
                slot_directory.push_back({first, second});
            }

            // Process records
            for (const auto &slot : slot_directory) {
                int offset = slot.first;
                int size = slot.second;
                string record_data(page_data + offset, size);
                istringstream iss(record_data);
                int id, manager_id, name_len, bio_len;
                iss.read(reinterpret_cast<char *>(&id), sizeof(id));
                iss.read(reinterpret_cast<char *>(&manager_id), sizeof(manager_id));
                iss.read(reinterpret_cast<char *>(&name_len), sizeof(name_len));
                // initialize name and bio with spaces
                string name(name_len, ' ');
                iss.read(&name[0], name_len);
                iss.read(reinterpret_cast<char *>(&bio_len), sizeof(bio_len));
                string bio(bio_len, ' ');
                iss.read(&bio[0], bio_len);
                vector<string> fields;
                fields.push_back(to_string(id));
                fields.push_back(name);
                fields.push_back(bio);
                fields.push_back(to_string(manager_id));
                Record r = Record(fields);
                records.push_back(r);
                // important to update cur_size
                cur_size += r.get_size();
            }

            return true;
        }

        if (bytes_read > 0) {
            cerr << "Incomplete read: Expected 4096 bytes, but only read " << bytes_read << " bytes." << endl;
        }

        if (in.eof()) {                         
            in.clear();            
            in.seekg(0, ios::beg);
        }

        return false;
    }
};

class LinearHashIndex {
private:
    const size_t maxCacheSize = 1; // Maximum number of pages in the buffer
    const int Page_SIZE = 4096;    // Size of each page in bytes
    int n;                         // The number of indexes (pages) being used
    int i;                         // The number of least-significant-bits of h(id) to check. Will need to increase i once n > 2^i
    int numRecords;                // Records currently in index. Used to test whether to increase n
    string fileName;
    int nextOverflowIndex;

    // Function to compute hash value for a given ID
    int compute_hash_value(int id) {
        int hash_value;
        hash_value = id % 4096;
        return hash_value;
    }

    bool insertRecordLinearly(fstream &indexFile, int pageIndex, const Record &record) {

        // Seek to the start of the page
        indexFile.seekg(pageIndex * Page_SIZE, ios::beg);

        // Read the current page from the file.
        Page page;
        if (!page.read_from_data_file(indexFile)) {
            page = Page();
        }

        if (page.insert_record_into_page(record)) {
            indexFile.seekp(pageIndex * Page_SIZE, ios::beg);
            page.write_into_data_file(indexFile);
            page.records.clear();
            page.slot_directory.clear();
            page.cur_size = 0;
            page.overflowPointerIndex = -1;
            return true;
        }
        int currentOverflowIndex = page.overflowPointerIndex;
        int currentIndex = pageIndex;
        while (true) {
            if (currentOverflowIndex == -1) {
                // No overflow page exists so create one.
                currentOverflowIndex = nextOverflowIndex;

                indexFile.seekp(currentIndex * Page_SIZE + Page_SIZE - sizeof(int), ios::beg);
                indexFile.write(reinterpret_cast<char *>(&currentOverflowIndex), sizeof(int));
                indexFile.close();

                // Initialize the new overflow page.
                Page newPage;
                newPage.insert_record_into_page(record);
                indexFile.seekp(currentOverflowIndex * Page_SIZE, ios::beg);
                newPage.write_into_data_file(indexFile);
                newPage.records.clear();
                newPage.slot_directory.clear();
                newPage.cur_size = 0;
                newPage.overflowPointerIndex = -1;

                nextOverflowIndex++;

                return true;
            }

            // Read the current overflow page from the file.
            indexFile.seekg(currentOverflowIndex * Page_SIZE, ios::beg);
            Page overflowPage;
            if (!overflowPage.read_from_data_file(indexFile)) {
                overflowPage = Page();
            }

            if (overflowPage.insert_record_into_page(record)) {
                indexFile.seekp(currentOverflowIndex * Page_SIZE, ios::beg);
                overflowPage.write_into_data_file(indexFile);
                overflowPage.records.clear();
                overflowPage.slot_directory.clear();
                overflowPage.cur_size = 0;
                overflowPage.overflowPointerIndex = -1;
                return true;
            }

            currentIndex = currentOverflowIndex;
            currentOverflowIndex = overflowPage.overflowPointerIndex;
        }
    }

    // Function to add a new record to an existing page in the index file
    void addRecordToIndex(int pageIndex, Page &page, Record &record) {
        // Open index file in binary mode for updating
        fstream indexFile(fileName, ios::binary | ios::in | ios::out);

        if (!indexFile) {
            cerr << "Error: Unable to open index file for adding record." << endl;
            return;
        }

        if (insertRecordLinearly(indexFile, pageIndex, record)) {

        } else {
            cout << "Record insertion failed." << endl;
            return;
        }

        numRecords++;
        // // Check and Take neccessary steps if capacity is reached:

        double averageRecordsPerPage = (double)numRecords / n;
        if (averageRecordsPerPage > 0.7) {
            indexFile.close();
            OverflowHandler();
        } else {
            indexFile.close();
        }
    }

    void OverflowHandler() {
        fstream indexFile(fileName, ios::in | ios::out | ios::binary);
        if (!indexFile) {
            cerr << "Error: Unable to open index file for splitting." << endl;
            return;
        }

        if (n >= 4096) {
            indexFile.close();
            return;
        }

        n++;
        if (n > (1 << i)) {
            i++;
        }

        int oldpageIndex = (n - 1) ^ (1 << (i - 1));

        Page oldPage;
        indexFile.seekg(oldpageIndex * Page_SIZE, ios::beg);
        if (!oldPage.read_from_data_file(indexFile)) {
            cerr << "Error: Unable to read page from index file." << endl;
            indexFile.close();
            return;
        }

        vector<Record> oldRecord;
        vector<Record> newRecord;
        for (const auto &record : oldPage.records) {
            int hashValue = compute_hash_value(record.id);
            int pageIndex = hashValue % (1 << i);
            
            if (pageIndex == n - 1) {
                newRecord.push_back(record);
            } else {
                oldRecord.push_back(record);
            }
        }
        
        oldPage.records.clear();
        oldPage.slot_directory.clear();
        oldPage.cur_size = 0;
        for (const auto &record : oldRecord) {
            oldPage.insert_record_into_page(record);
        }

        indexFile.seekp(oldpageIndex * Page_SIZE, ios::beg);
        oldPage.write_into_data_file(indexFile);

        // Check overflow pages
        int currentOverflowIndex = oldPage.overflowPointerIndex;
        while (currentOverflowIndex != -1) {
            oldPage = Page();
            oldRecord.clear();

            // Read the current overflow page from the file.
            indexFile.seekg(currentOverflowIndex * Page_SIZE, ios::beg);
            oldPage.read_from_data_file(indexFile);

            for (const auto &record : oldPage.records) {
                int hashValue = compute_hash_value(record.id);
                hashValue = hashValue % (1 << i);

                if (hashValue == n - 1) {
                    newRecord.push_back(record);
                } else {
                    oldRecord.push_back(record);
                }
            }

            oldPage.records.clear();
            oldPage.slot_directory.clear();
            oldPage.cur_size = 0;
            for (const auto &record : oldRecord) {
                oldPage.insert_record_into_page(record);
            }
            indexFile.seekp(currentOverflowIndex * Page_SIZE, ios::beg);
            oldPage.write_into_data_file(indexFile);

            currentOverflowIndex = oldPage.overflowPointerIndex;
        }

        Page newPage;
        for (const auto &record : newRecord) {
            insertRecordLinearly(indexFile, n-1, record);
        }

        indexFile.close();
    }

    // Function to search for a record by ID in a given page of the index file
    void searchRecordByIdInPage(int pageIndex, int id) {
        // Open index file in binary mode for reading
        ifstream indexFile(fileName, ios::binary | ios::in);

        // Seek to the appropriate position in the index file
        indexFile.seekg(pageIndex * Page_SIZE, ios::beg);

        // Read the page from the index file
        Page page;
        page.read_from_data_file(indexFile);

        // Check the main page
        for (const auto &record : page.records) {
            if (record.id == id) {
                cout << "Record found:\n";
                record.print();
                indexFile.close();
                return;
            }
        }

        // Check overflow pages
        int currentOverflowIndex = page.overflowPointerIndex;
        while (currentOverflowIndex != -1) {

            // clear the page object
            page.records.clear();
            page.slot_directory.clear();
            page.cur_size = 0;
            page.overflowPointerIndex = -1;

            // Read the current overflow page from the file.
            indexFile.seekg(currentOverflowIndex * Page_SIZE, ios::beg);
            page.read_from_data_file(indexFile);

            for (const auto &record : page.records) {
                if (record.id == id) {
                    cout << "Record found in overflow page:\n";
                    record.print();
                    indexFile.close();
                    return;
                }
            }

            currentOverflowIndex = page.overflowPointerIndex;
        }

        indexFile.close();

        cout << "Record with ID " << id << " not found.\n";
    }

public:
    LinearHashIndex(string indexFileName) : numRecords(0), fileName(indexFileName), nextOverflowIndex(5000) {
        n = 4; // Start with 4 buckets in index
        i = 2; // Need 2 bits to address 4 buckets

        fstream file(fileName, ios::in | ios::out | ios::binary | ios::trunc);
        Page emptyPage;
        for (int j = 0; j < 5000; j++) {
            file.seekp(j * Page_SIZE, ios::beg);
            emptyPage.write_into_data_file(file);
        }
        file.close();
    }

    // Function to create hash index from Employee CSV file
    void createFromFile(string csvFileName) {
        // Read CSV file and add records to index
        // Open the CSV file for reading
        ifstream csvFile(csvFileName);
        if (!csvFile) {
            cerr << "Error: Unable to open CSV file: " << csvFileName << endl;
            return;
        }

        string line;
        // Read each line from the CSV file
        while (getline(csvFile, line)) {
            // Parse the line and create a Record object
            stringstream ss(line);
            string item;
            vector<string> fields;
            while (getline(ss, item, ',')) {
                fields.push_back(item);
            }
            Record record(fields);

            int hashValue = compute_hash_value(record.id);
            int pageIndex = hashValue % (1 << i);
            
            Page page;

            addRecordToIndex(pageIndex, page, record);
        }

        // Close the CSV file
        csvFile.close();
    }

    // Function to search for a record by ID in the hash index
    void findAndPrintEmployee(int id) {
        int hash_value = compute_hash_value(id);
        int pageIndex = hash_value % (1 << i);
        searchRecordByIdInPage(pageIndex, id);
    }
};
