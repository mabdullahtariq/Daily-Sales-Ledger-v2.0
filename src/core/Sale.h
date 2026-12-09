#pragma once

// One sales transaction: one row in sales.csv.

#include <string>

#include "core/Money.h"
#include "core/PaymentMethod.h"

struct Sale {
    int id = 0;                          // Sales ID, unique, 1 or more
    std::string date;                    // YYYY-MM-DD, e.g. "2025-11-08"
    std::string item;                    // item name, never empty
    int quantity = 0;                    // 1 to 999999
    Cents unitPriceCents = 0;            // price of one unit, in cents
    PaymentMethod method = PaymentMethod::Cash;

    // The total is always calculated, never stored, so it can never be wrong.
    Cents totalCents() const { return unitPriceCents * quantity; }
};
