#pragma once

// Money is stored as a whole number of cents (paisa), never as a double.
//   PKR 250.75  is stored as  25075
// Whole numbers add up exactly, so totals never drift by a cent the way
// 0.1 + 0.2 does with floating-point numbers.

#include <cstdint>
#include <optional>
#include <string>

using Cents = std::int64_t;   // 64 bits: enough for 92 quadrillion rupees

// Highest unit price the ledger accepts: PKR 1,000,000,000.00
constexpr Cents kMaxUnitPriceCents = 100000000000LL;

// Read a price typed by a person or found in a CSV file.
// Accepted: "250", "250.7", "250.75", "250.", ".5"
// Rejected: "", ".", "-5", "1,250", "1.999" (more than 2 decimals),
//           anything above kMaxUnitPriceCents.
// Returns std::nullopt when the text is not a valid price.
std::optional<Cents> parseCents(const std::string& text);

// 25075 -> "250.75"   (plain number, used in CSV files)
std::string formatAmount(Cents cents);

// 125000075 -> "PKR 1,250,000.75"   (used on screen)
std::string formatPKR(Cents cents);
