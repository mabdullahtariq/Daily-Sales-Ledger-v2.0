#pragma once

// SalesLedger holds every sale in memory and enforces the business rules:
//   - every sale must pass validateSale()
//   - no two sales may share a Sales ID
//
// It does no file I/O and no screen I/O. Saving is the job of the storage
// layer, and talking to the user is the job of the console app or the GUI.
// (In the original program this was the global 'sales' array.)

#include <string>
#include <vector>

#include "core/Sale.h"

class SalesLedger {
public:
    // Adds a sale. Returns false (and fills 'error') if the sale is
    // invalid or its Sales ID is already used.
    bool addSale(Sale sale, std::string& error);

    // Replaces the sale that has the same Sales ID as 'updated'.
    // The Sales ID itself cannot change (it identifies the record).
    bool updateSale(Sale updated, std::string& error);

    // Removes the sale with this ID. Returns false if there is none.
    bool removeSale(int id);

    // Returns a pointer to the sale with this ID, or nullptr if there is none.
    // The pointer is only valid until the ledger is next changed.
    const Sale* findSale(int id) const;

    // Every sale whose item name contains 'text' (capital letters ignored)
    std::vector<Sale> searchByItem(const std::string& text) const;

    // Every sale whose date starts with 'period':
    //   "2025-11-08" -> that one day,  "2025-11" -> that whole month
    std::vector<Sale> salesInPeriod(const std::string& period) const;

    // The highest Sales ID + 1 (or 1 when empty). Used to suggest an ID.
    int nextAvailableId() const;

    const std::vector<Sale>& sales() const { return m_sales; }
    int count() const { return static_cast<int>(m_sales.size()); }
    bool isEmpty() const { return m_sales.empty(); }
    void clear() { m_sales.clear(); }

private:
    // Position of the sale with this ID in m_sales, or -1 (linear search,
    // fast enough for tens of thousands of records).
    int indexOf(int id) const;

    std::vector<Sale> m_sales;   // a vector grows as needed: no 500-record limit
};
