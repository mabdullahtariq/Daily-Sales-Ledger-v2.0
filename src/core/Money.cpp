#include "core/Money.h"

std::optional<Cents> parseCents(const std::string& text)
{
    Cents wholePart = 0;      // the rupees before the dot
    Cents fractionPart = 0;   // the digits after the dot
    int fractionDigits = 0;
    int digitCount = 0;
    bool seenDot = false;

    for (char c : text) {
        if (c == '.') {
            if (seenDot) return std::nullopt;          // a second dot
            seenDot = true;
        } else if (c >= '0' && c <= '9') {
            ++digitCount;
            if (!seenDot) {
                wholePart = wholePart * 10 + (c - '0');
                // Stop early so a very long number can never overflow
                if (wholePart > kMaxUnitPriceCents / 100) return std::nullopt;
            } else {
                ++fractionDigits;
                if (fractionDigits > 2) return std::nullopt;   // e.g. 1.999
                fractionPart = fractionPart * 10 + (c - '0');
            }
        } else {
            return std::nullopt;                       // letter, minus sign, comma...
        }
    }

    if (digitCount == 0) return std::nullopt;          // "" or "."

    // "250.7" means 70 cents, not 7 cents
    if (fractionDigits == 1) fractionPart *= 10;

    const Cents total = wholePart * 100 + fractionPart;
    if (total > kMaxUnitPriceCents) return std::nullopt;
    return total;
}

std::string formatAmount(Cents cents)
{
    std::string sign;
    if (cents < 0) {          // prices are never negative, but be safe
        sign = "-";
        cents = -cents;
    }
    const Cents rupees = cents / 100;
    const Cents paisa = cents % 100;
    return sign + std::to_string(rupees) + "." + (paisa < 10 ? "0" : "") + std::to_string(paisa);
}

std::string formatPKR(Cents cents)
{
    std::string plain = formatAmount(cents);          // e.g. "-1250000.75"

    std::string sign;
    if (!plain.empty() && plain[0] == '-') {
        sign = "-";
        plain.erase(0, 1);
    }

    // Split "1250000.75" into "1250000" and ".75"
    const std::size_t dot = plain.find('.');
    const std::string rupees = plain.substr(0, dot);
    const std::string decimals = plain.substr(dot);

    // Insert a comma every three digits, counting from the right
    std::string grouped;
    int counter = 0;
    for (std::size_t i = rupees.size(); i > 0; --i) {
        if (counter > 0 && counter % 3 == 0) grouped.insert(grouped.begin(), ',');
        grouped.insert(grouped.begin(), rupees[i - 1]);
        ++counter;
    }

    return "PKR " + sign + grouped + decimals;
}
