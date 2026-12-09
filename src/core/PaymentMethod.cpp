#include "core/PaymentMethod.h"

#include "core/StringUtils.h"

std::string paymentMethodToString(PaymentMethod method)
{
    switch (method) {
    case PaymentMethod::Cash:  return "Cash";
    case PaymentMethod::Card:  return "Card";
    case PaymentMethod::Other: return "Other";
    }
    return "Other";   // not reachable, but keeps every compiler happy
}

std::optional<PaymentMethod> parsePaymentMethod(const std::string& text)
{
    const std::string m = toLowerAscii(trim(text));
    if (m == "cash")  return PaymentMethod::Cash;
    if (m == "card")  return PaymentMethod::Card;
    if (m == "other") return PaymentMethod::Other;
    return std::nullopt;
}

int paymentMethodIndex(PaymentMethod method)
{
    return static_cast<int>(method);   // Cash = 0, Card = 1, Other = 2
}

PaymentMethod paymentMethodFromIndex(int index)
{
    if (index == 0) return PaymentMethod::Cash;
    if (index == 1) return PaymentMethod::Card;
    return PaymentMethod::Other;
}
