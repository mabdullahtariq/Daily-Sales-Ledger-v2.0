#pragma once

// The three payment methods the ledger accepts.
// Using an enum (instead of a plain string) means the compiler stops us
// from ever storing a payment method that does not exist.

#include <optional>
#include <string>

enum class PaymentMethod { Cash, Card, Other };

// How many payment methods there are (used for arrays of totals)
constexpr int kPaymentMethodCount = 3;

// Cash -> "Cash", Card -> "Card", Other -> "Other"
std::string paymentMethodToString(PaymentMethod method);

// "cash", " CARD ", "Other" ... -> the matching enum value.
// Capital letters and surrounding spaces do not matter.
// Returns std::nullopt (no value) if the text is not a known method.
std::optional<PaymentMethod> parsePaymentMethod(const std::string& text);

// Cash -> 0, Card -> 1, Other -> 2 (for indexing arrays)
int paymentMethodIndex(PaymentMethod method);

// 0 -> Cash, 1 -> Card, 2 -> Other
PaymentMethod paymentMethodFromIndex(int index);
