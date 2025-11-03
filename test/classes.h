#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>
#include <cstring>
#include <cmath>

using namespace std;

class Record {
public:
    int id, manager_id; // Employee ID and their manager's ID
    string bio, name; // Fixed length string to store employee name and biography
    
    Record() {}

    Record(vector<string> &fields) {
        id = stoi(fields[0]);
        name = fields[1];
        bio = fields[2];
        manager_id = stoi(fields[3]);
    }

    // Function to get the size of the record
    int get_size() const {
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
    
    bool deserialize(const char* data, int& offset) {
        memcpy(&id, data + offset, sizeof(id));
        offset += sizeof(id);
        
        memcpy(&manager_id, data + offset, sizeof(manager_id));
        offset += sizeof(manager_id);
        
        int name_len;
        memcpy(&name_len, data + offset, sizeof(name_len));
        offset += sizeof(name_len);
        name = string(data + offset, name_len);
        offset += name_len;
        
        int bio_len;
        memcpy(&bio_len, data + offset, sizeof(bio_len));
        offset += sizeof(bio_len);
        bio = string(data + offset, bio_len);
        offset += bio_len;
        
        return true;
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
    vector<Record> records; // Data_Area containing the records
    vector<pair<int, int>> slot_directory; // Slot directory containing offset and size of each record
    int cur_size = 0; // Current size of the page including the overflow page pointer. if you also write the length of slot directory change it accordingly.
    int overflowPointer = -1;  // Initially set to -1, indicating the page has no overflow page. 
                               // Update it to the position of the overflow page when one is created.

    static const int PAGE_SIZE = 4096;


    // Function to insert a record into the page
    bool insert_record_into_page(const Record &r) {
        int record_size = r.get_size();
        int no_of_slots = slot_directory.size();
        int slot_size = (no_of_slots + 1) * 8 + 8;
        
        if (cur_size + record_size + slot_size > PAGE_SIZE) { //Check if page size limit exceeded, considering slot directory size
            return false; // Cannot insert the record into this page
        } else {
            records.push_back(r);
            slot_directory.push_back({cur_size, record_size});
            cur_size += record_size; 
             // TO_DO: update slot directory information
            return true;
        }
    }

    // Function to write the page to a binary output stream. 
    void write_into_data_file(ostream &out) const {
        char page_data[4096] = {0}; // Buffer to hold page data
        int offset = 0;

        // Write records into page_data buffer
        for (const auto &record: records) {
            string serialized = record.serialize();
            memcpy(&page_data[offset], serialized.c_str(), serialized.size());
            offset += serialized.size();
        }

        // TODO:
        //  - Write slot_directory in reverse order into page_data buffer.
        //  - Write overflowPointerIndex into page_data buffer.
        //  You should write the first entry of the slot_directory, which have the info about the first record at the bottom of the page, before overflowPointerIndex.

        // Write the page_data buffer to the output stream
        
        int no_of_slots = slot_directory.size();
        int slot_size = no_of_slots * 8;
        int slot_start = PAGE_SIZE - 8 - slot_size;
        int position = slot_start;
        
        for(int i = no_of_slots - 1; i>=0; i--){
          memcpy(&page_data[position], &slot_directory[i].first, sizeof(int));
          position += sizeof(int);
          memcpy(&page_data[position], &slot_directory[i].second, sizeof(int));
          position += sizeof(int);
        }
        
        memcpy(&page_data[PAGE_SIZE - 8], &no_of_slots, sizeof(int));
        memcpy(&page_data[PAGE_SIZE - 4], &overflowPointer, sizeof(int));
        out.write(page_data, PAGE_SIZE);
    }

    // Function to read a page from a binary input stream
    bool read_from_data_file(istream &in) {
        char page_data[4096] = {0}; // Buffer to hold page data
        in.read(page_data, 4096); // Read data from input stream

        streamsize bytes_read = in.gcount();
        
        if(bytes_read != 4096){
          return false;
        }
        
        
        records.clear();
        slot_directory.clear();
        
        // TODO: Process data to fill the records, slot_directory, and overflowPointerIndex
        memcpy(&overflowPointer, &page_data[PAGE_SIZE - 4], sizeof(int));
        int no_of_slots = 0;
        memcpy(&no_of_slots, &page_data[PAGE_SIZE - 8], sizeof(int));
        int slot_directory_size = no_of_slots * 8;
        int slot_directory_start = PAGE_SIZE - 8 - slot_directory_size;
        int position = slot_directory_start;
        vector<pair<int,int>> temp_slots;
        
        for (int i = 0; i < no_of_slots; i++) {
        int offset, length;
            memcpy(&offset, &page_data[position], sizeof(int));
            position += sizeof(int);
            memcpy(&length, &page_data[position], sizeof(int));
            position += sizeof(int);
            temp_slots.push_back({offset, length});
        }
        
        slot_directory.resize(no_of_slots);
            
        for(int i=0; i< no_of_slots; i++){
              slot_directory[i] = temp_slots[no_of_slots - 1 - i];
        }
            
        for(int i = 0; i< no_of_slots; i++){
              Record temp_record;
              int offset = slot_directory[i].first;
              temp_record.deserialize(page_data, offset);
              records.push_back(temp_record);
        }
            
        if(!slot_directory.empty()){
            auto last_slot = slot_directory.back();
            cur_size = last_slot.first + last_slot.second;
        }
        else{
            cur_size = 0;
        }
        return true;
    }
};

class LinearHashIndex {
private:
    int split;  // Split pointer
    int no_of_buckets;  // Current number of buckets
    int overflowPage;   // Next available overflow page
    //int hashBase;
    string fileName;
    fstream indexFile;
    
    static const int RESERVED_PAGES = 5000;

    // Function to compute hash value for a given ID
    int compute_hash_value(int id) {
        int valueHash = id % 4096;

        /*if (valueHash < split) {
            valueHash = id % (2 * hashBase);  // Use h2 for split buckets
        }*/

        return valueHash;
    }

    // Function to read a page from disk
    Page readPage(int pageNo) {
        Page p;
        indexFile.clear();
        indexFile.seekg(pageNo * Page::PAGE_SIZE, ios::beg);
        p.read_from_data_file(indexFile);
        return p;
    }

    // Function to write a page to disk
    void writePage(int pageNo, const Page &p) {
        indexFile.clear();
        indexFile.seekp(pageNo * Page::PAGE_SIZE, ios::beg);
        p.write_into_data_file(indexFile);
        indexFile.flush();
    }

    // Function to add a new record to an existing page in the index file
    void addRecordToIndex(int pageIndex, const Record &record, bool doSplitCheck) {
        // Open index file in binary mode for updating
        if (!indexFile) {
            cerr << "Error: Unable to open index file for adding record." << endl;
            return;
        }

        int currentBucket = pageIndex;
        Page currentPage = readPage(currentBucket);

        // Try to insert into current bucket or its overflow chain
        while (!currentPage.insert_record_into_page(record)) {
            if (currentPage.overflowPointer != -1) {
                writePage(currentBucket, currentPage);
                currentBucket = currentPage.overflowPointer;
                currentPage = readPage(currentBucket);
            } else {
                // Create new overflow page if needed
                if (overflowPage >= RESERVED_PAGES){
                Page newPage;
                int newOverflowPageNum = overflowPage++;
                currentPage.overflowPointer = newOverflowPageNum;
                writePage(currentBucket, currentPage);
                
                currentBucket = newOverflowPageNum;
                currentPage = newPage;
                //break;
                }
            }
        }

        writePage(currentBucket, currentPage);
        if(doSplitCheck && no_of_buckets < RESERVED_PAGES){
        // Check if we need to handle overflow
            double occupancy = calculateOccupancy(pageIndex);
            if (occupancy > 0.7) {
                OverflowHandler();
            }
        }
    }

    // Calculate occupancy of a bucket and its overflow chain
    double calculateOccupancy(int bucket) {
        double usedBucket = 0;
        int pageCount = 0;
        int currentBucket = bucket;

        while (true) {
            Page p = readPage(currentBucket);
            usedBucket += p.cur_size;
            pageCount++;
            if (p.overflowPointer == -1) break;
            currentBucket = p.overflowPointer;
        }

        return usedBucket / (pageCount * Page::PAGE_SIZE);
    }

    void OverflowHandler() {
        // Split the bucket at the split pointer
        int bucketToSplit = split;
        vector<Record> recordsToRedistribute;

        // Collect all records from the bucket and its overflow chain
        int currentBucket = bucketToSplit;
        while (true) {
            Page p = readPage(currentBucket);
            for (const auto &record : p.records) {
                recordsToRedistribute.push_back(record);
            }
            
            // Clear the current page
            Page emptyPage;
            writePage(currentBucket, emptyPage);
            
            if (p.overflowPointer == -1) break;
            currentBucket = p.overflowPointer;
        }

        // Create new bucket
        int newBucket = no_of_buckets;
        no_of_buckets++;
        Page emptyPage;
        writePage(newBucket, emptyPage);

        // Redistribute records
        for (auto &record : recordsToRedistribute) {
            int newBucketForRecord = compute_hash_value(record.id);
            addRecordToIndex(newBucketForRecord, record, false);
        }

        // Update split pointer and handle base doubling if needed
        split++;
        /*
        if (split == hashBase) {
            split = 0;
            hashBase = 2* hashBase;
        }
        */
    }


public:
    LinearHashIndex(string indexFileName) 
        : fileName(indexFileName) {
        // Open file with truncation to create/clear the file
        indexFile.open(fileName, ios::binary | ios::in | ios::out | ios::trunc);
        if (!indexFile) {
            cerr << "Error: Unable to create/open index file." << endl;
            exit(EXIT_FAILURE);
        }
        //hashBase = 4096;
        // Initialize parameters
        split = 0;
        no_of_buckets = 4096;
        overflowPage = RESERVED_PAGES;
        
        // Initialize empty pages for all reserved space
        Page emptyPage;
        for (int i = 0; i < no_of_buckets; i++) {
            indexFile.seekp(i * Page::PAGE_SIZE, ios::beg);
            emptyPage.write_into_data_file(indexFile);
        }
        indexFile.flush();
    }

    // Function to create hash index from Employee CSV file
    void createFromFile(const string &csvFileName) {
        ifstream csvFile(csvFileName);
        if (!csvFile) {
            cerr << "Error: Unable to open CSV file." << endl;
            return;
        }

        string line;
        while (getline(csvFile, line)) {
            // Skip empty lines
            if (line.empty()) continue;

            // Parse CSV line
            stringstream ss(line);
            string item;
            vector<string> fields;
            
            while (getline(ss, item, ',')) {
                fields.push_back(item);
            }

            // Validate record fields
            if (fields.size() != 4) {
                cerr << "Warning: Skipping invalid record with " << fields.size() << " fields" << endl;
                continue;
            }

            // Create and insert record
            Record record(fields);
            int bucket = compute_hash_value(record.id);
            addRecordToIndex(bucket, record, true);
        }

        csvFile.close();
        indexFile.clear();
        indexFile.seekg(0, ios::beg);
    }

    // Function to search for a record by ID in the hash index
    void findAndPrintEmployee(int id) {
        if (!indexFile) {
            cerr << "Error: Index file not open." << endl;
            return;
        }

        int bucket = compute_hash_value(id);
        bool found = false;
        int currentBucket = bucket;

        // Search through the bucket and its overflow chain
        while (true) {
            Page page = readPage(currentBucket);
            
            // Search current page
            for (const auto &record : page.records) {
                if (record.id == id) {
                    record.print();
                    found = true;
                }
            }

            // Exit if record found or no more overflow pages
            if (found || page.overflowPointer == -1) {
                break;
            }
            currentBucket = page.overflowPointer;
        }

        if (!found) {
            cout << "Employee with ID " << id << " not found." << endl;
        }
    }

    // Destructor to ensure file is properly closed
    ~LinearHashIndex() {
        if (indexFile.is_open()) {
            indexFile.close();
        }
    }
};