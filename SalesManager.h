
// SalesManager.h - Manages product sales and history
#pragma once

#include <vector>
#include "FileManager.h"
#include "Product.h"
#include "ProductManager.h"

class SalesManager {
public:

    // Constructor to initialize managers
    SalesManager(ProductManager* productManager, FileManager* fileManager);

    // Load previous sales history
    bool loadHistory();

    // Sell product and generate sale record
    bool sellProductInteractive(SaleRecord& completedSale);

    // Display all sales records
    void displaySalesHistory() const;

    // Undo the most recent sale
    bool undoSale(const SaleRecord& sale);

    // Return total number of sales
    int getSalesCount() const;

private:

    // Pointers to other managers
    ProductManager* productManager;
    FileManager* fileManager;

    // Store all sales records
    std::vector<SaleRecord> history;

    // ID for the next sale
    int nextSaleId;
};
