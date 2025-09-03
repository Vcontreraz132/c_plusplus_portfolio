#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <filesystem>
#include <algorithm>
#include <memory>
#include <sstream>
#include <limits>

#include "functions.hpp"

// item concrete overrides
void Item::display() const {
    std::cout << "ID: " << id << ", Name: " << name << ", Price: " << price << ", Quantity: " << quantity << '\n';
}
void Item::serialize(std::ostream& os) const {
    os << getType() << ',' << id << ',' << name << ',' << price << ',' << quantity << '\n';
}

// Liquid overrides
void LiquidItem::display() const {
    std::cout << "ID: " << id << ", Name: " << name << ", Price: " << price << ", Quantity: " << quantity << " Container: " << containerType << ", Volume: " << volume << ", Notes: " << notes << std::endl;
}
void LiquidItem::serialize(std::ostream& os) const {
    os << getType() << ',' << id << ',' << name << ',' << price << ',' << quantity << ',' << containerType << ',' << volume << ',' << notes << '\n';
}

int createSave(std::string save_directory) {
    std::string save_file_name = "";

    // create new file
    std::cout << "Please create a new save file: ";
    std::getline(std::cin, save_file_name);

    // if save file does not end with .csv, append it
    if(save_file_name.find(".csv") == std::string::npos) {
        save_file_name += ".csv"; // append .csv to the save file name
    }
    // check if save file name is empty
    if(save_file_name.empty()) {
        std::cerr << "Save file name cannot be empty" << std::endl;
        return -1; // return error code
    }
    // check if save file name is valid
    if(save_file_name.find_first_of("/\\") != std::string::npos) {
        std::cerr << "Invalid save file name: " << save_file_name << std::endl;
        return -1; // return error code
    }
    // check if save file name is too long
    if(save_file_name.length() > 255) {
        std::cerr << "Save file name is too long: " << save_file_name << std::endl;
        return -1; // return error code
    }

    std::string full_directory = save_directory + "/" + save_file_name;
    std::ofstream new_save(full_directory);
    if(new_save.is_open()) {
        std::cout << "File created successfully" << std::endl;
        // Write header to the new save file, standardized
        new_save << "Type,ID,Name,Price,Quantity\n";
        new_save.close();
    } else {

        std::cerr << "File error: Unable to open file" << std::endl;
    }
    
    return 0;
}

// factory function: csv to object
static inline bool isHeaderLine(const std::string& line) {
    // handle case and spacing tolerance
    return line.rfind("Type,", 0) == 0;
}

std::unique_ptr<BaseItem> createItemFromCSV(const std::string& line) {

    if(line.empty()) return nullptr; // check for empty line
    if(isHeaderLine(line)) return nullptr; // check for header line

    std::stringstream ss(line);
    std::vector<std::string> columns;
    std::string cell;

    while(std::getline(ss, cell, ',')) columns.push_back(cell);

    if(columns.size() < 5) return nullptr; // must have at least 5 columns for generic item type,id,name,price,quantity
    
    // generic item fields common to all item types
    const std::string& item_type = columns[0];
    const std::string& item_id = columns[1];
    const std::string& item_name = columns[2];
    const std::string& item_price = columns[3];
    const std::string& item_quantity = columns[4];

    try {
        int id = std::stoi(item_id); // convert ID to integer
        double price = std::stod(item_price); // convert Price to double
        int quantity = std::stoi(item_quantity); // convert Quantity to integer

        if (item_type == "Item") {
            return std::make_unique<Item>(id, item_name, price, quantity);
        } else if (item_type == "LiquidItem") {
            std::string containerType = (columns.size() > 5) ? columns[5] : "";
            double volume = (columns.size() > 6) ? std::stod(columns[6]) : 0.0;
            std::string notes = (columns.size() > 7) ? columns[7] : "";
            return std::make_unique<LiquidItem>(id, item_name, price, quantity, containerType, volume, notes);
        }

        /* expand for future item types ie "Liquid", "Gas" etc.*/

        // if item type does not match any known type, return nullptr and skip
        return nullptr;
    } catch(...) {
        return nullptr;
    }
}



std::vector<std::unique_ptr<BaseItem>> loadSave(std::string full_directory) {
    std::vector<std::unique_ptr<BaseItem>> allItems; // Vector to hold all items

    std::ifstream save_file(full_directory);

    if (!save_file.is_open()) {
        std::cerr << "File error: Unable to open file" << std::endl;
        return allItems; // Return empty vector if file cannot be opened
    }

    std::string line;
    while(std::getline(save_file, line)) {
        if (auto item = createItemFromCSV(line)) { // Create an item from the CSV line
            allItems.push_back(std::move(item)); // Add the item to the vector
        }
        // silently skip header or invalid lines
    }
    save_file.close();
    std::cout << "File loaded successfully" << std::endl;
    return allItems;
}



bool scanSaveDirectory(std::string save_directory, std::string target_extension) {
    bool save_file_exists = false; // flag to check if save file exists
    for(const auto& entry : std::filesystem::directory_iterator(save_directory)) {

        // Check if the entry is a regular file
        if(std::filesystem::is_regular_file(entry.status())) {
            // Check if the file has the target extension
            if(entry.path().extension() == target_extension) {
                std::cout << entry.path().filename() << std::endl; // print valid save file
                save_file_exists = true; // set flag to true
                // continue to scan directory for more valid files
            } else {
                std::cout << entry.path().filename() << std::endl; // print invalid file
                // continue to scan directory for more files
            }
        }
    }
    return save_file_exists; // return true if at least one valid save file exists
}


// flowchart: print menu options; subroutine B: add item remove item modify item search, show all
void printMenu() {
    std::cout << "Menu Options:\n" 
              << "1. Add Item\n"
              << "2. Remove Item\n"
              << "3. Modify Item\n"
              << "4. Search Item\n"
              << "5. Show All Items\n"
              << "6. Exit\n";
}

void showAllItems(const std::vector<std::unique_ptr<BaseItem>>& allItems) {
    std::cout << "All Items:" << std::endl;


    std::vector<const BaseItem*> sortedItems;
    sortedItems.reserve(allItems.size()); // reserve space for sorted items

    for (const auto& item : allItems) {
        sortedItems.push_back(item.get()); // 
    }

    std::sort(sortedItems.begin(), sortedItems.end(), [](const BaseItem* a, const BaseItem* b) {
        return a->getName() < b->getName();
    });

    for(const auto* item : sortedItems) {
        item->display(); // Display each item
    }
    std::cin.get(); // Wait for user input before returning to the menu 
}



void addItem(std::vector<std::unique_ptr<BaseItem>>& allItems, std::string full_directory) {
    
    std::string type;
    std::cout << "Select item type: \n"
              << "[1] Generic Item\n"
              << "[2] Liquid Item\n";
    
    std::getline(std::cin, type);
    if(type.empty() || type.length() > 1 || (type[0] < '1' || type[0] > '2')) {
        std::cout << "Invalid entry. Please try again." << std::endl;
        return; // exit function if input is invalid
    }
    bool isLiquid = (type == "2" || type == "Liquid" || type == "liquid"); // check if user selected liquid item type
    // repeat for different item types in the future
    // bool isGas


    int id;
    std::string name;
    double price;
    int quantity;

    // validate each input, if invalid cancel item creation
    std::cout << "Enter Item ID: ";
    std::cin >> id;
    if(std::cin.fail() || id < 0) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n'); // Clear the input buffer
        throw std::invalid_argument("Invalid ID input. Please enter a valid positive number.");
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

    std::cout << "Enter Item Name: ";
    std::getline(std::cin, name);
    if(name.empty()) {
        throw std::invalid_argument("Item name cannot be empty.");
    }

    std::cout << "Enter Item Price: ";
    std::cin >> price;
    if(std::cin.fail() || price < 0) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        throw std::invalid_argument("Invalid price input. Please enter a valid positive number.");
    }
    std::cin.ignore(); // Ignore the newline character left in the input buffer

    std::cout << "Enter Item Quantity: ";
    std::cin >> quantity;
    if(std::cin.fail() || quantity < 0) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        throw std::invalid_argument("Invalid quantity input. Please enter a valid non-negative number.");
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n'); // Clear the input buffer after reading all inputs

    if(isLiquid) {
        std::string containerType;
        double volume;
        std::string notes;

        std::cout << "Enter Container Type (e.g., barrel/tank/bottle): ";
        std::getline(std::cin, containerType);

        std::cout << "Enter Volume in liters: ";
        std::cin >> volume;
        if(std::cin.fail() || volume < 0) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            throw std::invalid_argument("Invalid volume input. Please enter a valid non-negative number.");
        }
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        std::cout << "Enter any additional notes if necessary: ";
        std::getline(std::cin, notes);

        auto newLiquidItem = std::make_unique<LiquidItem>(id, name, price, quantity, containerType, volume, notes); // Create a new liquid item using the LiquidItem constructor
        newLiquidItem->display(); // display new item to user
        allItems.push_back(std::move(newLiquidItem)); // Move the new liquid item into the vector
    } else {
        // default to generic item type
        auto newItem = std::make_unique<Item>(id, name, price, quantity); // Create a new item using the Item constructor
        newItem->display();
        allItems.push_back(std::move(newItem)); // Move the new item into the vector
    }

    saveToFile(allItems, full_directory);
    std::cout << "Item added successfully" << std::endl;
}



void removeItem(std::vector<std::unique_ptr<BaseItem>>& allItems) {
    if(allItems.empty()) {
        std::cout << "No items to remove." << std::endl;
        return; // Exit if there are no items
    }

    std::string input;
    std::cout << "Enter the ID or name of the item to remove: ";
    std::cin >> input;
    if(std::cin.fail() || input.empty()) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n'); // Clear the input buffer
        std::cout << "Invalid input. Please enter a valid ID or name." << std::endl;
        return;
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n'); // Clear the input buffer after reading the input

    // Find the item by ID or name
    auto it = std::remove_if(allItems.begin(), allItems.end(), [&](const std::unique_ptr<BaseItem>& item) {
        return std::to_string(item->getId()) == input || item->getName() == input;
    });

    if(it != allItems.end()) {
        // Item found, remove it
        allItems.erase(it, allItems.end());
        std::cout << "Item removed successfully." << std::endl;
    } else {
        std::cout << "Item not found." << std::endl;
        return; // Exit if item not found
    }
}


void printModifyMenu() {
    std::cout << "Modify Item Options:\n"
              << "1. Change Name\n"
              << "2. Change Price\n"
              << "3. Change Quantity\n"
              << "4. Undo Last Action\n"
              << "5. Exit\n";
}



void modifyItem(std::vector<std::unique_ptr<BaseItem>>& allItems) {

    if(allItems.empty()) {
        std::cout << "No items to modify" <<std::endl;
        return;
    }

    // before modifying, create backup vector
    std::vector<std::unique_ptr<BaseItem>> backupItems = backupVector(allItems); // create backup vector before modifying
    
    // take in vector and prompt user for name or id of item to modify
    std::string input;
    std::cout << "Enter the ID or name of the item to modify: ";
    std::cin >> input;
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n'); // clear input buffer to prevent newline issues
    
    auto it = std::find_if(allItems.begin(), allItems.end(), [&](const std::unique_ptr<BaseItem>& item) {
        return std::to_string(item->getId()) == input || item->getName() == input;
    });

    if(it == allItems.end()) {
        std::cout << "Item not found" << std::endl;
        return;
    }
        
    bool modifying = true;
    while(modifying) {
        printModifyMenu();
        std::string choice;
        std::cout << "Enter your choice: ";
        std::getline(std::cin, choice);

        // check if input is valid
        if(choice.empty() || choice.length() > 1 || (choice[0] < '1' || choice[0] > '5')) {
            std::cout << "Invalid entry. Please try again." << std::endl;
            continue; // Skip to the next iteration
        }
        if(choice[0] != '4') {
            backupItems = backupVector(allItems); // create backup vector each time an item is modified
        }

        switch(choice[0]) {
            case '1': { // change item name
                std::string newName;
                std::cout << "Enter new name: ";
                std::getline(std::cin, newName);
                (*it)->setName(newName); // call setName of selected item
                (*it)->display(); // confirm that name has changed
                std::cout << "Name changed successfully" << std::endl;
                break;
            }

            case '2': { // change item price
                double newPrice;
                std::cout << "Enter new item price: ";
                std::cin >> newPrice;
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                (*it)->setPrice(newPrice);
                (*it)->display(); // confirm that price has changed
                std::cout << "Price changed successfully" << std::endl;
                break;
            }

            case '3': { // change item quantity
                int newQuantity;
                std::cout << "Enter new item quantity: ";
                std::cin >> newQuantity;
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                (*it)->setQuantity(newQuantity);
                (*it)->display();
                std::cout << "Quantity changed successfully" << std::endl;
                break;
            }

            case '4': { // undo
                undoLastAction(allItems, backupItems);
                // it may no longer be valid, try to find item again just in case

                it = std::find_if(allItems.begin(), allItems.end(), [&](const std::unique_ptr<BaseItem>& item) {
                    return std::to_string(item->getId()) == input || item->getName() == input;
                });

                if (it != allItems.end()) {
                    (*it)->display();
                }
                break;
            }

            case '5': {
                std::cout << "Modifications complete" << std::endl;
                modifying = false;
                break;
            }

            default : {
                std::cout << "Invalid entry" << std::endl;
                continue;
            }
        }
    }
}

void saveToFile(const std::vector<std::unique_ptr<BaseItem>>& allItems, const std::string& full_directory) {
    std::ofstream save_file(full_directory, std::ios::trunc); // open file and overwrite existing data

    if (!save_file.is_open()) {
        std::cerr << "Error: Unable to open save file" << std::endl;
        return;
    }

    // std::vector<std::unique_ptr<BaseItem>> sortedItems = allItems;
    std::vector<const BaseItem*> sortedItems;

    sortedItems.reserve(allItems.size());

    for (const auto& item : allItems) {
        sortedItems.push_back(item.get());
    }

    std::sort(sortedItems.begin(), sortedItems.end(), [](const BaseItem* a, const BaseItem* b) {
        return a->getId() < b->getId();
    });

    save_file << "Type,ID,Name,Price,Quantity\n"; // file header
    for(const auto* item : sortedItems) {
        item->serialize(save_file); // serialize each item to the file
    }
        save_file.close();
        std::cout << "Items saved to file successfully!" << std::endl;
}

void searchItem(const std::vector<std::unique_ptr<BaseItem>>& allItems) {
    std::string input;
    std::cout << "Enter the ID or name of the item to search: ";
    std::getline(std::cin, input);

    auto it = std::find_if(allItems.begin(), allItems.end(), [&](const std::unique_ptr<BaseItem>& item) {
        return std::to_string(item->getId()) == input || item->getName() == input;
    });

    if(it != allItems.end()) {
        std::cout << "Item found: ";
        (*it)->display();
        std::cin.get(); // Wait for user input before returning to the menu
    } else {
        std::cout << "Item not found." << std::endl;
    }
}

std::vector<std::unique_ptr<BaseItem>> backupVector(const std::vector<std::unique_ptr<BaseItem>>& allItems) { // create backup vector each time an item is added / removed / modified
    // function to be used by undo function
    std::vector<std::unique_ptr<BaseItem>> backupItems;
    backupItems.reserve(allItems.size());
    for (const auto& item : allItems) {
        backupItems.push_back(item->clone());
    }
    std::cout << "DEBUG: Backup created with " << backupItems.size() << " items." << std::endl;
    return backupItems; // return the backup vector
}

void undoLastAction(std::vector<std::unique_ptr<BaseItem>>& allItems, const std::vector<std::unique_ptr<BaseItem>>& backupItems) {
    // function to undo last action
    if(backupItems.empty()) {
        std::cout << "No actions to undo." << std::endl;
        return; // Exit if there are no actions to undo
    }
    allItems.clear();
    allItems.reserve(backupItems.size());
    for (const auto& item : backupItems) {
        allItems.push_back(item->clone());
    }
    std::cout << "Last action undone." << std::endl;
}