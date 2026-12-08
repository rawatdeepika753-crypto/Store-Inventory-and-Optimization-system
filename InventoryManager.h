// InventoryManager.h - Member 3: low stock, restock queue, expiry analysis and discounts.

#pragma once

#include <queue>
#include <string>
#include <vector>

#include "FileManager.h"
#include "Product.h"
#include "ProductManager.h"

class InventoryManager {
public:

    // Business rules used for inventory management.
    // Target stock = 2 x reorder level
    static constexpr int TARGET_STOCK_MULTIPLIER = 2;  
    //Products expiring within 7 days are near expiry
    static constexpr int NEAR_EXPIRY_DAYS = 7;   
    //20% discount for near expiry products
    static constexpr int DISCOUNT_PERCENT = 20;        

    // Constructor: connects InventoryManager with ProductManager and FileManager.
    InventoryManager(ProductManager* productManager, FileManager* fileManager);
    // Loads pending and closed restock requests from the file.
    bool loadRestockRequests();
    // Saves all restock requests into the file.
    bool saveRestockRequests() const;
    // Returns the total number of pending restock requests.
    int getPendingCount() const;
     // Displays stock information of all products.
    void displayInventoryStatus() const;
    // Finds and displays low-stock products.
    // Returns the total number of low-stock products.
    int checkLowStock() const;
    // Creates restock requests for products having low stock.
    int createRestockRequests();
    // Displays pending restock requests and previously closed requests.
    void displayRestockRequests() const;
    // Processes the oldest restock request and updates product quantity.
    // Returns true if the stock was successfully changed.
    bool fulfillNextRestockRequest();
    // Checks product expiry dates and displays expired or near-expiry products.
    void analyzeExpiry(const std::string& today) const;
    // Applies discounts to eligible near-expiry products.
    // Returns the number of products eligible for the discount.
    int applyNearExpiryDiscounts(const std::string& today);
    // Calculates the target stock required for a product.
    static int calculateTargetStock(const Product& product);

private:

    // Pointer to ProductManager for accessing and updating products.
    ProductManager* productManager;

    // Pointer to FileManager for saving and loading restock information.
    FileManager* fileManager;

    // Queue stores pending restock requests.
    // FIFO means First In First Out (oldest request is processed first).
    std::queue<RestockRequest> pendingRequests;

    // Vector stores the history of fulfilled and cancelled requests.
    std::vector<RestockRequest> closedRequests;

    // Stores the ID to be assigned to the next restock request.
    int nextRequestId;

    // Checks whether a product already has a pending restock request.
    bool hasPendingRequest(int productId) const;
};
