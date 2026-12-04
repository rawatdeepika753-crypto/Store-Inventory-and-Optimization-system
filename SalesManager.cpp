
// Handles the process of selling a product.

#include "SalesManager.h"

#include <iomanip>
#include <iostream>

#include "Utils.h"

using std::cout;

// Initialize managers and sale ID
SalesManager::SalesManager(ProductManager* pm, FileManager* fm)
    : productManager(pm), fileManager(fm), nextSaleId(1) {}

// Load previous sales history from file
bool SalesManager::loadHistory() {
    history.clear();
    int skipped = 0;
    if (!fileManager->loadSalesFromFile(history, skipped)) return false;

    // Find the next available sale ID
    nextSaleId = 1;
    for (std::size_t i = 0; i < history.size(); ++i) {
        if (history[i].saleId >= nextSaleId) nextSaleId = history[i].saleId + 1;
    }
    return true;
}

// Return total number of sales
int SalesManager::getSalesCount() const {
    return static_cast<int>(history.size());
}

// Sell product by taking input from user
bool SalesManager::sellProductInteractive(SaleRecord& completedSale) {
    cout << "\n--- Sell a Product ---\n";

    // Check whether products are available
    if (productManager->getProductCount() == 0) {
        cout << "There are no products in the store yet.\n";
        return false;
    }

    // Search product using ID
    int id = Utils::readInt("Enter product ID to sell: ", 1, ProductManager::MAX_PRODUCT_ID);
    Product* product = productManager->findProductById(id);

    if (product == nullptr) {
        cout << "Product with ID " << id << " was not found. Sale cancelled.\n";
        return false;
    }

    // Display product details and price
    cout << "Product : " << product->name << " (" << product->category << ")\n";
    cout << "In stock: " << product->quantity << "\n";
    cout << "Price   : Rs " << Utils::formatMoney(product->discountedPrice);
    if (product->discountedPrice < product->price) {
        cout << " (discounted from Rs " << Utils::formatMoney(product->price) << ")";
    }
    cout << "\n";

    // Check stock availability
    if (product->quantity == 0) {
        cout << "This product is out of stock. Sale cancelled.\n";
        return false;
    }

    // Take quantity from user
    int quantity = Utils::readInt("Quantity to sell: ", 1, ProductManager::MAX_QUANTITY);
    if (quantity > product->quantity) {
        cout << "Insufficient stock: only " << product->quantity << " available, requested "
             << quantity << ". Sale cancelled.\n";
        return false;
    }

    // Calculate total bill
    double unitPrice = product->discountedPrice;
    double total = Utils::roundMoney(unitPrice * quantity);
    cout << "Bill: " << quantity << " x Rs " << Utils::formatMoney(unitPrice)
         << " = Rs " << Utils::formatMoney(total) << "\n";

    // Confirm sale
    if (!Utils::readYesNo("Confirm sale? (y/n): ")) {
        cout << "Sale cancelled.\n";
        return false;
    }

    // Reduce stock after confirmation
    product->quantity -= quantity;
    if (!productManager->saveToFile()) {
        product->quantity += quantity;
        cout << "Sale cancelled because stock could not be saved.\n";
        return false;
    }

    // Create and store sale record
    SaleRecord sale;
    sale.saleId = nextSaleId++;
    sale.dateTime = Utils::getSystemDateTime();
    sale.productId = product->id;
    sale.productName = product->name;
    sale.quantity = quantity;
    sale.unitPrice = unitPrice;
    sale.totalBill = total;
    history.push_back(sale);

    // Append sale record to file
    if (!fileManager->saveSalesToFile(sale)) {
        cout << "Warning: the sale could not be written to sales.txt.\n";
    }

    // Display sale confirmation
    cout << "Sale completed. Sale ID " << sale.saleId << ", total Rs " << Utils::formatMoney(total) << ".\n";

    // Check whether stock has reached reorder level
    if (product->quantity <= product->reorderLevel) {
        cout << "WARNING: stock of '" << product->name << "' is now " << product->quantity
             << " (reorder level " << product->reorderLevel << ").\n";
    }

    completedSale = sale;
    return true;
}

// Display complete sales history
void SalesManager::displaySalesHistory() const {
    cout << "\n--- Sales History ---\n";

    if (history.empty()) {
        cout << "No sales have been recorded yet.\n";
        return;
    }

    // Display table headings
    cout << std::left << std::setw(8) << "SaleID" << std::setw(21) << "Date/Time" << std::setw(8)
         << "ProdID" << std::setw(22) << "Product" << std::right << std::setw(5) << "Qty"
         << std::setw(11) << "Unit Rs" << std::setw(12) << "Total Rs" << "\n";
    cout << std::string(87, '-') << "\n";

    // Display each sale and calculate revenue
    double revenue = 0.0;
    for (std::size_t i = 0; i < history.size(); ++i) {
        const SaleRecord& s = history[i];
        cout << std::left << std::setw(8) << s.saleId << std::setw(21) << s.dateTime << std::setw(8)
             << s.productId << std::setw(22) << Utils::truncate(s.productName, 20) << std::right
             << std::setw(5) << s.quantity << std::setw(11) << Utils::formatMoney(s.unitPrice)
             << std::setw(12) << Utils::formatMoney(s.totalBill) << "\n";
        revenue += s.totalBill;
    }

    // Display total sales and revenue
    cout << "Total sales: " << history.size() << "   Total revenue: Rs " << Utils::formatMoney(revenue) << "\n";
}

// Undo the most recent sale
bool SalesManager::undoSale(const SaleRecord& sale) {

    // Only the latest sale can be undone
    if (history.empty() || history.back().saleId != sale.saleId) {
        cout << "Cannot undo: this is not the most recent sale.\n";
        return false;
    }

    // Find the product whose sale must be reversed
    Product* product = productManager->findProductById(sale.productId);
    if (product == nullptr) {
        cout << "Cannot undo: product " << sale.productId << " no longer exists.\n";
        return false;
    }

    // Restore stock and remove sale from history
    product->quantity += sale.quantity;
    history.pop_back();
    nextSaleId = sale.saleId;

    // Save updated product and sales records
    bool productsSaved = productManager->saveToFile();
    bool salesSaved = fileManager->saveAllSalesToFile(history);

    if (!productsSaved || !salesSaved) {
        cout << "Warning: the undo was applied in memory but a file could not be updated.\n";
    }

    return true;
}
