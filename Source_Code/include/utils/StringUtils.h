#ifndef STRING_UTILS_H
#define STRING_UTILS_H

#include <string>
#include <vector>
#include <algorithm>
#include <sstream>
#include <iomanip>

/**
 * @file StringUtils.h
 * @brief String utility functions for the Media Player project.
 *
 * Provides common helper functions such as trim, toLower, toUpper, split,
 * and media-player-specific formatters (e.g., formatDuration).
 */
namespace Utils {

/**
 * @brief Remove leading whitespace from a string (Left Trim).
 * @param str The string to modify (passed by reference).
 * @return A reference to the trimmed string.
 */
std::string& ltrim(std::string& str);

/**
 * @brief Remove trailing whitespace from a string (Right Trim).
 * @param str The string to modify (passed by reference).
 * @return A reference to the trimmed string.
 */
std::string& rtrim(std::string& str);

/**
 * @brief Remove both leading and trailing whitespace from a string.
 * @param str The string to modify (passed by reference).
 * @return A reference to the trimmed string.
 */
std::string& trim(std::string& str);

/**
 * @brief Remove leading and trailing whitespace (const overload — returns a copy).
 * @param str The input string.
 * @return A new string with whitespace trimmed.
 */
std::string trim(const std::string& str);

/**
 * @brief Convert an entire string to lowercase.
 * @param str The input string.
 * @return A new lowercase string.
 */
std::string toLower(const std::string& str);

/**
 * @brief Convert an entire string to uppercase.
 * @param str The input string.
 * @return A new uppercase string.
 */
std::string toUpper(const std::string& str);

/**
 * @brief Split a string into a vector of substrings by a delimiter.
 * @param str The string to split.
 * @param delimiter The delimiter character.
 * @return A vector containing the resulting substrings.
 *
 * Example: split("a,b,c", ',') -> {"a", "b", "c"}
 */
std::vector<std::string> split(const std::string& str, char delimiter);

/**
 * @brief Format a duration in seconds as "mm:ss" or "hh:mm:ss".
 * @param totalSeconds The total number of seconds.
 * @return A formatted time string (e.g., "03:45" or "01:23:45").
 *
 * Used to display Duration and Current Time in the player UI.
 * [FR-PB-03] Real-time display
 */
std::string formatDuration(int totalSeconds);

/**
 * @brief Check whether a string ends with the given suffix.
 * @param str The string to check.
 * @param suffix The suffix to look for.
 * @return true if @p str ends with @p suffix.
 *
 * Used for file-format filtering (e.g., endsWith(filename, ".mp3")).
 * [FBS-04] Format filter
 */
bool endsWith(const std::string& str, const std::string& suffix);

/**
 * @brief Check whether a string starts with the given prefix.
 * @param str The string to check.
 * @param prefix The prefix to look for.
 * @return true if @p str starts with @p prefix.
 */
bool startsWith(const std::string& str, const std::string& prefix);

/**
 * @brief Compare two strings without regard to case.
 * @param a The first string.
 * @param b The second string.
 * @return true if the two strings are equal (case-insensitive).
 *
 * [UC 1.2] Case-insensitive search
 */
bool equalsIgnoreCase(const std::string& a, const std::string& b);

/**
 * @brief Check whether @p haystack contains @p needle (case-insensitive).
 * @param haystack The string to search within.
 * @param needle The substring to search for.
 * @return true if @p haystack contains @p needle.
 *
 * [UC 1.2] Media search — substring matching
 */
bool containsIgnoreCase(const std::string& haystack, const std::string& needle);

} // namespace Utils

#endif // STRING_UTILS_H
