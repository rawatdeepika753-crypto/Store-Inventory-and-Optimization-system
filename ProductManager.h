// ProductManager.h -  product management on a singly linked list + binary-search index.
#pragma once
#include <vector>

#include "FileManager.h"
#include "Product.h"

class ProductManager {
public:
    // Maximum allowed product ID and quantity

    static constexpr int MAX_PRODUCT_ID = 999999;
    static constexpr int MAX_QUANTITY = 1000000;
    // Constructor and destructor

    explicit ProductManager(FileManager* fileManager);
    ~ProductManager();
    // Prevent copying of ProductManager objects

    ProductManager(const ProductManager&) = delete;
    ProductManager& operator=(const ProductManager&) = delete;

    // File storage
    bool loadFromFile();
    bool saveToFile() const;

    // Menu operations (they read user input, change the list and save products.txt)
    //return new ID or 0 if nothing was added
    int addProductInteractive();   
    void displayAllProducts() const;
    void searchProductInteractive();
    //beforeChange= copy of old values
    bool updateProductInteractive(Product& beforeChange);   
    //deletedCopy = copy of removed product 
    bool deleteProductInteractive(Product& deletedCopy);    

    // Core operations used by other modules (no user input, no saving)
    //appends a newnode at the tail
    bool insertProduct(const Product& product);        
    bool deleteProductById(int id);
    // overwrite fields of the node with snapshot.id
    bool restoreProduct(const Product& snapshot);   
    // binary search; nullptr if missing
    Product* findProductById(int id);                  
    Product* getHead() const;
    int getProductCount() const;

private:    
    // Stores product ID and its node address
    struct IndexEntry {
        int id;
        Product* node;
    };
    // Data members
    FileManager* fileManager;
    Product* head;
    int productCount;
    // Sorted index used for binary search
    std::vector<IndexEntry> searchIndex;   
    bool indexValid;
    // Helper functions
    void rebuildSearchIndex();
    void invalidateIndex();
    void clearList();
};
