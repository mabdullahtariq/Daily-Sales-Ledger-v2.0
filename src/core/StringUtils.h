#pragma once

// Small text helpers shared by the whole program.
// (These were trim() and toLower() in the original single-file version.)

#include <string>

// Remove spaces, tabs and '\r' from the start and end of the text.
// ('\r' matters because Windows files end every line with "\r\n".)
std::string trim(const std::string& text);

// Change A-Z to a-z. Other characters (digits, Urdu, accents) are unchanged.
std::string toLowerAscii(std::string text);

// True if 'needle' appears anywhere inside 'haystack', ignoring A-Z/a-z case.
// An empty needle is found in every text.
bool containsIgnoreCase(const std::string& haystack, const std::string& needle);

// True if the text is not empty and contains only the digits 0-9.
bool isAllDigits(const std::string& text);
