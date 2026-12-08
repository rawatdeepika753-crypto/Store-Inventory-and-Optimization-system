
// Include ProductManager class
#include "ProductManager.h"

#include <algorithm>
#include <iomanip>
#include <iostream>

#include "Utils.h"

using std::cout;

namespace {

// Prints the column headings of the product table.
void printProductHeader() {
    cout << std::left << std::setw(8) << "ID" << std::setw(22) << "Name" << std::setw(15) << "Category"
         << std::right << std::setw(6) << "Qty" << std::setw(9) << "Reorder" << std::setw(10) << "Price"
         << std::setw(12) << "Disc.Price" << "  " << std::left << "Expiry" << "\n";
    cout << std::string(86, '-') << "\n";
}

// Prints the details of one product in table format.
void printProductRow(const Product& p) {
    cout << std::left << std::setw(8) << p.id << std::setw(22) << Utils::truncate(p.name, 20)
         << std::setw(15) << Utils::truncate(p.category, 13) << std::right << std::setw(6) << p.quantity
         << std::setw(9) << p.reorderLevel << std::setw(10) << Utils::formatMoney(p.price)
         << std::setw(12) << Utils::formatMoney(p.discountedPrice) << "  " << std::left << p.expiryDate << "\n";
}

// Checks whether two products have identical details, excluding their linked-list pointers.
bool sameValues(const Product& a, const Product& b) {
    return a.name == b.name && a.category == b.category && a.quantity == b.quantity &&
           a.reorderLevel == b.reorderLevel && a.price == b.price &&
           a.discountedPrice == b.discountedPrice && a.expiryDate == b.expiryDate;
}

}  // End of anonymous namespace


// Constructor: Initializes the file manager pointer and linked list.
ProductManager::ProductManager(FileManager* fm)
    : fileManager(fm), head(nullptr), productCount(0), indexValid(false) {}

// Destructor: Releases all dynamically allocated linked-list nodes.
ProductManager::~ProductManager() {
    clearList();
}

// Deletes all nodes from the linked list and resets the product count.
void ProductManager::clearList() {
    invalidateIndex();

    // Traverses the list and deletes each node.
    while (head != nullptr) {
        Product* toDelete = head;
        head = head->next;
        delete toDelete;
    }

    productCount = 0;
}

// Clears the search index because its stored node pointers may no longer be valid.
void ProductManager::invalidateIndex() {
    searchIndex.clear();     // Drop all node pointers BEFORE any node is deleted.
    indexValid = false;
}


// ---------- File storage ----------

// Loads products from the file into the linked list.
bool ProductManager::loadFromFile() {
    clearList();
    int skipped = 0;

    if (!fileManager->loadProductsFromFile(head, skipped)) {
        return false;
    }

    // Counts the products loaded into the linked list.
    productCount = 0;
    for (Product* c = head; c != nullptr; c = c->next) ++productCount;

    // The search index must be rebuilt after loading.
    invalidateIndex();
    return true;
}

// Saves the current linked-list data into the product file.
bool ProductManager::saveToFile() const {
    return fileManager->saveProductsToFile(head);
}


// ---------- Binary search ----------

// Builds a sorted index containing product IDs and their corresponding node pointers.
// Sorting this index takes O(n log n) time.
void ProductManager::rebuildSearchIndex() {
    searchIndex.clear();

    // Copies each product's ID and node address into the vector.
    for (Product* c = head; c != nullptr; c = c->next) {
        IndexEntry entry;
        entry.id = c->id;
        entry.node = c;
        searchIndex.push_back(entry);
    }

    // Sorts the index in ascending order of product IDs.
    std::sort(searchIndex.begin(), searchIndex.end(),
              [](const IndexEntry& a, const IndexEntry& b) { return a.id < b.id; });

    // Marks the index as updated.
    indexValid = true;
}

// Searches for a product ID using binary search.
// Returns the product's node address or nullptr if it does not exist.
Product* ProductManager::findProductById(int id) {

    // Builds the index if it is missing or outdated.
    if (!indexValid) rebuildSearchIndex();

    int low = 0;
    int high = static_cast<int>(searchIndex.size()) - 1;

    // Binary search repeatedly divides the search range into halves.
    while (low <= high) {
        int mid = low + (high - low) / 2;

        if (searchIndex[mid].id == id) return searchIndex[mid].node;

        if (searchIndex[mid].id < id)
            low = mid + 1;       // Search the right half.
        else
            high = mid - 1;      // Search the left half.
    }

    return nullptr;              // Product ID was not found.
}


// ---------- Core list operations ----------

// Inserts a new product at the end of the linked list.
bool ProductManager::insertProduct(const Product& product) {

    // Rejects invalid IDs and duplicate product IDs.
    if (product.id <= 0 || findProductById(product.id) != nullptr) return false;

    // Dynamically creates a new node containing the product.
    Product* node = new Product(product);
    node->next = nullptr;

    // If the list is empty, the new node becomes the head.
    if (head == nullptr) {
        head = node;
    } else {
        // Traverses to the last node.
        Product* tail = head;
        while (tail->next != nullptr) tail = tail->next;

        // Connects the last node to the new node.
        tail->next = node;
    }

    ++productCount;

    // The search index must be updated after insertion.
    invalidateIndex();
    return true;
}

// Deletes a product from the linked list using its ID.
bool ProductManager::deleteProductById(int id) {
    Product* previous = nullptr;
    Product* current = head;

    // Searches for the required product node.
    while (current != nullptr && current->id != id) {
        previous = current;
        current = current->next;
    }

    // Returns false if the product does not exist.
    if (current == nullptr) return false;

    // Clears the index before deleting the node to avoid dangling pointers.
    invalidateIndex();

    // If deleting the first node, update the head.
    if (previous == nullptr)
        head = current->next;
    else
        previous->next = current->next;  // Connects the previous node to the next node.

    delete current;
    --productCount;

    return true;
}

// Restores the details of an existing product using a saved snapshot.
bool ProductManager::restoreProduct(const Product& snapshot) {
    Product* node = findProductById(snapshot.id);

    // Cannot restore if the product ID does not exist.
    if (node == nullptr) return false;

    Product* oldNext = node->next;

    // Copies the saved product details into the existing node.
    *node = snapshot;

    // Preserves the original linked-list connection.
    node->next = oldNext;
    return true;
}

// Returns the address of the first node of the linked list.
Product* ProductManager::getHead() const {
    return head;
}

// Returns the total number of products in the linked list.
int ProductManager::getProductCount() const {
    return productCount;
}


// ---------- Menu operations ----------

// Takes product details from the user and adds a new product.
int ProductManager::addProductInteractive() {
    cout << "\n--- Add New Product ---\n";

    Product product;

    // Reads and validates the product ID.
    product.id = Utils::readInt("Product ID (1-999999): ", 1, MAX_PRODUCT_ID);

    // Prevents duplicate product IDs.
    if (findProductById(product.id) != nullptr) {
        cout << "A product with ID " << product.id << " already exists. Nothing was added.\n";
        return 0;
    }

    // Reads the remaining product details.
    product.name = Utils::readText("Product name: ");
    product.category = Utils::readText("Category: ");
    product.quantity = Utils::readInt("Quantity in stock: ", 0, MAX_QUANTITY);
    product.reorderLevel = Utils::readInt("Reorder level (warn when stock is at or below this): ", 1, MAX_QUANTITY);
    product.price = Utils::roundMoney(Utils::readDouble("Price (Rs): ", 0.01));

    // Initially, discounted price is equal to the normal price.
    product.discountedPrice = product.price;

    product.expiryDate = Utils::readExpiryDate("Expiry date (YYYY-MM-DD, or NA if it does not expire): ");

    // Inserts the product into the linked list.
    if (!insertProduct(product)) {
        cout << "Could not add the product.\n";
        return 0;
    }

    cout << "Product added successfully.\n";

    // Saves the updated list into the file.
    if (!saveToFile()) cout << "Warning: the product is in memory but could not be saved to file.\n";

    return product.id;
}

// Displays all products stored in the linked list.
void ProductManager::displayAllProducts() const {
    cout << "\n--- All Products ---\n";

    // Handles the case where no products exist.
    if (head == nullptr) {
        cout << "No products found.\n";
        return;
    }

    printProductHeader();

    // Traverses the linked list and displays each product.
    for (const Product* c = head; c != nullptr; c = c->next)
        printProductRow(*c);

    cout << "Total products: " << productCount << "\n";
}

// Searches for a product using its ID entered by the user.
void ProductManager::searchProductInteractive() {
    cout << "\n--- Search Product by ID ---\n";

    int id = Utils::readInt("Enter product ID: ", 1, MAX_PRODUCT_ID);

    // Uses the binary search index to find the product.
    Product* product = findProductById(id);

    if (product == nullptr) {
        cout << "Product with ID " << id << " was not found.\n";
        return;
    }

    cout << "Product found:\n";
    printProductHeader();
    printProductRow(*product);
}

// Allows the user to update an existing product's details.
// beforeChange stores the original details for possible undo operations.
bool ProductManager::updateProductInteractive(Product& beforeChange) {
    cout << "\n--- Update Product ---\n";

    int id = Utils::readInt("Enter product ID to update: ", 1, MAX_PRODUCT_ID);
    Product* product = findProductById(id);

    if (product == nullptr) {
        cout << "Product with ID " << id << " was not found.\n";
        return false;
    }

    // Displays the current product details before updating.
    cout << "Current details:\n";
    printProductHeader();
    printProductRow(*product);

    cout << "Press Enter to keep the current value of a field.\n";

    // Creates a temporary copy so the original values remain unchanged while reading input.
    Product updated = *product;

    // Reads new values. Pressing Enter keeps the existing value.
    updated.name = Utils::readText("Name [" + product->name + "]: ", &product->name);
    updated.category = Utils::readText("Category [" + product->category + "]: ", &product->category);
    updated.quantity = Utils::readInt("Quantity [" + std::to_string(product->quantity) + "]: ",
                                      0, MAX_QUANTITY, &product->quantity);
    updated.reorderLevel = Utils::readInt("Reorder level [" + std::to_string(product->reorderLevel) + "]: ",
                                          1, MAX_QUANTITY, &product->reorderLevel);
    updated.price = Utils::roundMoney(Utils::readDouble("Price [" + Utils::formatMoney(product->price) + "]: ",
                                                        0.01, &product->price));
    updated.expiryDate = Utils::readExpiryDate("Expiry date [" + product->expiryDate + "]: ", &product->expiryDate);

    // A new price or expiry date resets the discounted price.
    if (updated.price != product->price || updated.expiryDate != product->expiryDate) {
        updated.discountedPrice = updated.price;
        cout << "Note: discounted price was reset to the (new) normal price.\n";
    }

    // Avoids updating and saving if no values have changed.
    if (sameValues(updated, *product)) {
        cout << "No changes were made.\n";
        return false;
    }

    // Saves the original product details before making changes.
    beforeChange = *product;
    beforeChange.next = nullptr;

    // Updates the existing node with the new details.
    restoreProduct(updated);

    cout << "Product updated successfully.\n";

    // Saves the updated product information.
    if (!saveToFile()) cout << "Warning: the change is in memory but could not be saved to file.\n";

    return true;
}

// Allows the user to delete a product after confirmation.
// deletedCopy stores the removed product details for possible undo operations.
bool ProductManager::deleteProductInteractive(Product& deletedCopy) {
    cout << "\n--- Delete Product ---\n";

    int id = Utils::readInt("Enter product ID to delete: ", 1, MAX_PRODUCT_ID);
    Product* product = findProductById(id);

    if (product == nullptr) {
        cout << "Product with ID " << id << " was not found.\n";
        return false;
    }

    // Displays the product that is about to be deleted.
    printProductHeader();
    printProductRow(*product);

    // Asks the user to confirm deletion.
    if (!Utils::readYesNo("Delete this product? (y/n): ")) {
        cout << "Delete cancelled.\n";
        return false;
    }

    // Saves a copy of the product before deleting its node.
    deletedCopy = *product;
    deletedCopy.next = nullptr;

    // Deletes the product from the linked list.
    // The old product pointer must not be used after deletion.
    deleteProductById(id);

    cout << "Product deleted successfully.\n";

    // Saves the updated linked list into the file.
    if (!saveToFile()) cout << "Warning: the change is in memory but could not be saved to file.\n";

    return true;
}
