<<<<<<< HEAD
=======
//Handles all the product management operations 
>>>>>>> rebuild-contributions
// Product.h - shared data model used by ALL modules.
// Product      : one node of the singly linked list (the shared in-memory collection).
// SaleRecord   : one completed sale (stored in sales.txt).
// RestockRequest: one restock request (stored in restock.txt, queued in memory).
#pragma once
#include <string>

struct Product {
    int id = 0;
    std::string name;
    std::string category;
    int quantity = 0;
    int reorderLevel = 0;
    double price = 0.0;
// equals price when no discount is active
    double discountedPrice = 0.0;
//"YYYY-MM-DD" or "NA" (does not expire)
    std::string expiryDate = "NA";       
 // next node in the singly linked list
    Product* next = nullptr;            
};

struct SaleRecord {
    int saleId = 0;
 // "YYYY-MM-DD HH:MM:SS" (system clock)
    std::string dateTime;                
    int productId = 0;
    std::string productName;
    int quantity = 0;
    double unitPrice = 0.0;
    double totalBill = 0.0;
};

struct RestockRequest {
    int requestId = 0;
    int productId = 0;
    std::string productName;
 // stock level when the request was created
    int currentQuantity = 0;  
 // targetStock - currentQuantity
    int requestedQuantity = 0;  
 // YYYY-MM-DD
    std::string dateRequested;
  // PENDING, FULFILLED or CANCELLED
    std::string status = "PENDING"; 
// "-" while pending
    std::string dateClosed = "-";        
};
