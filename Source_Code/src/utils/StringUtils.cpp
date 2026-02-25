/**
 * @file StringUtils.cpp
 * @brief Implementation of common string utility functions.
 */

#include "include/utils/StringUtils.h"

namespace Utils {

std::string& ltrim(std::string& str) {
    // Find the first non-whitespace character
    auto it = std::find_if(str.begin(), str.end(), [](unsigned char ch) {
        return !std::isspace(ch);
    });
    // Erase all characters from the beginning up to that position
    str.erase(str.begin(), it);
    return str;
}

std::string& rtrim(std::string& str) {
    // Find the last non-whitespace character (reverse iterator)
    auto it = std::find_if(str.rbegin(), str.rend(), [](unsigned char ch) {
        return !std::isspace(ch);
    });
    // Erase all characters from that position to the end
    str.erase(it.base(), str.end());
    return str;
}

std::string& trim(std::string& str) {
    // Apply left-trim then right-trim
    return ltrim(rtrim(str));
}

std::string trim(const std::string& str) {
    // Create a copy and trim it
    std::string result = str;
    return trim(result);
}

std::string toLower(const std::string& str) {
    std::string result = str;
    std::transform(result.begin(), result.end(), result.begin(),
        [](unsigned char c) { return std::tolower(c); });
    return result;
}

std::string toUpper(const std::string& str) {
    std::string result = str;
    std::transform(result.begin(), result.end(), result.begin(),
        [](unsigned char c) { return std::toupper(c); });
    return result;
}

std::vector<std::string> split(const std::string& str, char delimiter) {
    std::vector<std::string> tokens;
    std::stringstream ss(str);
    std::string token;
    
    while (std::getline(ss, token, delimiter)) {
        // Skip empty tokens
        if (!token.empty()) {
            tokens.push_back(token);
        }
    }
    return tokens;
}

std::string formatDuration(int totalSeconds) {
    // Handle negative values
    if (totalSeconds < 0) {
        return "00:00";
    }
    
    int hours = totalSeconds / 3600;
    int minutes = (totalSeconds % 3600) / 60;
    int seconds = totalSeconds % 60;
    
    std::ostringstream oss;
    
    // If hours > 0, format as hh:mm:ss
    if (hours > 0) {
        oss << std::setfill('0') << std::setw(2) << hours << ":"
            << std::setfill('0') << std::setw(2) << minutes << ":"
            << std::setfill('0') << std::setw(2) << seconds;
    } else {
        // Otherwise format as mm:ss
        oss << std::setfill('0') << std::setw(2) << minutes << ":"
            << std::setfill('0') << std::setw(2) << seconds;
    }
    
    return oss.str();
}

bool endsWith(const std::string& str, const std::string& suffix) {
    if (suffix.size() > str.size()) {
        return false;
    }
    // Compare the tail of the string against the suffix (case-insensitive)
    return std::equal(suffix.rbegin(), suffix.rend(), str.rbegin(),
        [](char a, char b) {
            return std::tolower(static_cast<unsigned char>(a)) == 
                   std::tolower(static_cast<unsigned char>(b));
        });
}

bool startsWith(const std::string& str, const std::string& prefix) {
    if (prefix.size() > str.size()) {
        return false;
    }
    return str.compare(0, prefix.size(), prefix) == 0;
}

bool equalsIgnoreCase(const std::string& a, const std::string& b) {
    if (a.size() != b.size()) {
        return false;
    }
    return std::equal(a.begin(), a.end(), b.begin(),
        [](char charA, char charB) {
            return std::tolower(static_cast<unsigned char>(charA)) == 
                   std::tolower(static_cast<unsigned char>(charB));
        });
}

bool containsIgnoreCase(const std::string& haystack, const std::string& needle) {
    if (needle.empty()) {
        return true;
    }
    if (needle.size() > haystack.size()) {
        return false;
    }
    
    // Convert both strings to lowercase and search
    std::string lowerHaystack = toLower(haystack);
    std::string lowerNeedle = toLower(needle);
    
    return lowerHaystack.find(lowerNeedle) != std::string::npos;
}

} // namespace Utils
