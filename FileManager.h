// FileManager.h - Handles all file reading and writing operations.
// It keeps file handling centralized in one class.
#pragma once
// Used to implement FIFO (First In First Out) for restock requests.
#include <queue>
// Used to store file paths as strings.
#include <string> 
// Used to store collections of sales and restock records.
#include <vector>

// Includes Product, SaleRecord and RestockRequest structures/classes.
#include "Product.h"

class FileManager {
public:
     // Constructor: Sets the folder where all data files are stored.
    // Default folder is the current directory (".")
// dataFolder: folder that contains products.txt, sales.txt and restock.txt.
    explicit FileManager(const std::string& dataFolder = ".");

    // Creates products.txt, sales.txt and restock.txt if they do not exist.
    // Existing files are not overwritten.
    // Returns true if initialization is successful.
// Creates any missing data file (with a comment header). Never overwrites existing files.
    bool initializeFiles() const;

    // products.txt -> builds the linked list (head must be nullptr). Malformed lines are skipped.
    bool loadProductsFromFile(Product*& head, int& skippedLines) const;
    bool saveProductsToFile(const Product* head) const;

    // sales.txt: history is appended one record at a time; rewritten only by undo.
    bool loadSalesFromFile(std::vector<SaleRecord>& sales, int& skippedLines) const;
    bool saveSalesToFile(const SaleRecord& sale) const;               // append
    bool saveAllSalesToFile(const std::vector<SaleRecord>& sales) const; // rewrite (undo)

    // restock.txt: pending requests (FIFO order) + closed requests (history).
    bool loadRestockFromFile(std::queue<RestockRequest>& pending,
                             std::vector<RestockRequest>& closedRequests,
                             int& skippedLines) const;
    bool saveRestockToFile(const std::queue<RestockRequest>& pending,
                           const std::vector<RestockRequest>& closedRequests) const;

private:
    // File paths

    std::string productsPath;
    std::string salesPath;
    std::string restockPath;
    // Create file only if missing

    bool createFileIfMissing(const std::string& path, const std::string& header) const;
};
