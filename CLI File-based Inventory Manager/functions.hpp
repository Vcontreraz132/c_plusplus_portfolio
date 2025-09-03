/*Retool classes for polymorphism*/
#ifndef FUNCTIONS_HPP
#define FUNCTIONS_HPP

#include <string>
#include <vector>
#include <memory>
#include <iosfwd> // for std::ostream

// new base item class
class BaseItem {
protected:
    int id;
    std::string name;
    double price;
    int quantity;


    public:
        BaseItem(int id = 0, std::string name = "", double price = 0.0, int quantity = 0) // Constructor
        : id(id), name(name), price(price), quantity(quantity) {}

        virtual ~BaseItem() = default; // destructor

        virtual void init(int id_, const std::string& name_, double price_, int quantity_) {
        id = id_; name = name_; price = price_; quantity = quantity_;
    }

        virtual void display() const = 0;
        virtual void serialize(std::ostream& os) const = 0; // writes one line in csv file, pass the format as parameter
        virtual std::unique_ptr<BaseItem> clone() const = 0; // create a deep copy
        virtual std::string getType() const = 0; // get the type of the item

        // getters
        int getId() const { return id; }
        std::string getName() const { return name; }
        double getPrice() const { return price; }
        int getQuantity() const { return quantity; }

        // setters
        void setName(const std::string& newName) { name = newName; }
        void setPrice(double newPrice) { price = newPrice; }
        void setQuantity(int newQuantity) { quantity = newQuantity; }
};

// default item
class Item : public BaseItem {
    public:
        using BaseItem::BaseItem;

        void display() const override;
        void serialize(std::ostream& os) const override;
        std::unique_ptr<BaseItem> clone() const override {
            return std::make_unique<Item>(*this);
        }
        std::string getType() const override {
            return "Item";
        }
};

// Liquid Item
class LiquidItem : public BaseItem {
    std::string containerType; // bottle, barrel, tank
    double volume; // in liters, add logic to add 'L' when displayed
    std::string notes; // extra information about item

    public:
        LiquidItem(int id = 0, const std::string& name = "", double price = 0.0, int quantity = 0,
                   const std::string& containerType = "", double volume = 0.0, const std::string& notes = "")
            : BaseItem(id, name, price, quantity), containerType(containerType), volume(volume), notes(notes) {}

        // getters
        const std::string& getContainerType() const { return containerType; }
        double getVolume() const { return volume; }
        const std::string& getNotes() const { return notes; }

        // setters
        void setContainerType(const std::string& c) { containerType = c; }
        void setVolume(double v) { volume = v; }
        void setNotes(const std::string& n) { notes = n; }

        // overrides
        void display() const override;
        void serialize(std::ostream& os) const override;
        std::unique_ptr<BaseItem> clone() const override { return std::make_unique<LiquidItem>(*this); }
        std::string getType() const override { return "LiquidItem"; }
};

int createSave(std::string save_directory);
bool scanSaveDirectory(std::string save_directory, std::string target_extension);
void printMenu();

std::unique_ptr<BaseItem> createItemFromCSV(const std::string& line);
std::vector<std::unique_ptr<BaseItem>> loadSave(std::string full_directory);

void showAllItems(const std::vector<std::unique_ptr<BaseItem>>& allItems);
void addItem(std::vector<std::unique_ptr<BaseItem>>& allItems, std::string full_directory);
void removeItem(std::vector<std::unique_ptr<BaseItem>>& allItems);
void modifyItem(std::vector<std::unique_ptr<BaseItem>>& allItems);
void saveToFile(const std::vector<std::unique_ptr<BaseItem>>& allItems, const std::string& full_directory);
void searchItem(const std::vector<std::unique_ptr<BaseItem>>& allItems);

std::vector<std::unique_ptr<BaseItem>> backupVector(const std::vector<std::unique_ptr<BaseItem>>& allItems);

void undoLastAction(std::vector<std::unique_ptr<BaseItem>>& allItems, const std::vector<std::unique_ptr<BaseItem>>& backupItems);

#endif // FUNCTIONS_HPP