#include <gtest/gtest.h>
#include "utils/StringUtils.h"

using namespace Utils;

TEST(StringUtilsTest, LTrim) {
    std::string s1 = "   hello";
    EXPECT_EQ(ltrim(s1), "hello");
    
    std::string s2 = "hello";
    EXPECT_EQ(ltrim(s2), "hello");
    
    std::string s3 = "";
    EXPECT_EQ(ltrim(s3), "");
    
    std::string s4 = "   ";
    EXPECT_EQ(ltrim(s4), "");
}

TEST(StringUtilsTest, RTrim) {
    std::string s1 = "hello   ";
    EXPECT_EQ(rtrim(s1), "hello");
    
    std::string s2 = "hello";
    EXPECT_EQ(rtrim(s2), "hello");
    
    std::string s3 = "";
    EXPECT_EQ(rtrim(s3), "");
    
    std::string s4 = "   ";
    EXPECT_EQ(rtrim(s4), "");
}

TEST(StringUtilsTest, Trim) {
    std::string s1 = "   hello   ";
    EXPECT_EQ(trim(s1), "hello");
    
    // Test const version
    const std::string s2 = "   const   ";
    EXPECT_EQ(trim(s2), "const");
}

TEST(StringUtilsTest, ToLower) {
    EXPECT_EQ(toLower("Hello"), "hello");
    EXPECT_EQ(toLower("HELLO"), "hello");
    EXPECT_EQ(toLower("hello"), "hello");
    EXPECT_EQ(toLower(""), "");
}

TEST(StringUtilsTest, ToUpper) {
    EXPECT_EQ(toUpper("Hello"), "HELLO");
    EXPECT_EQ(toUpper("HELLO"), "HELLO");
    EXPECT_EQ(toUpper("hello"), "HELLO");
    EXPECT_EQ(toUpper(""), "");
}

TEST(StringUtilsTest, Split) {
    std::string s = "a,b,c";
    auto parts = split(s, ',');
    ASSERT_EQ(parts.size(), 3);
    EXPECT_EQ(parts[0], "a");
    EXPECT_EQ(parts[1], "b");
    EXPECT_EQ(parts[2], "c");
    
    // Empty parts skipped
    s = "a,,c";
    parts = split(s, ',');
    ASSERT_EQ(parts.size(), 2);
    EXPECT_EQ(parts[0], "a");
    EXPECT_EQ(parts[1], "c");
    
    // No delimiter
    s = "abc";
    parts = split(s, ',');
    ASSERT_EQ(parts.size(), 1);
    EXPECT_EQ(parts[0], "abc");
}

TEST(StringUtilsTest, FormatDuration) {
    EXPECT_EQ(formatDuration(0), "00:00");
    EXPECT_EQ(formatDuration(61), "01:01");
    EXPECT_EQ(formatDuration(3600), "01:00:00");
    EXPECT_EQ(formatDuration(3661), "01:01:01");
    EXPECT_EQ(formatDuration(-5), "00:00"); // Negative case
}

TEST(StringUtilsTest, EndsWith) {
    EXPECT_TRUE(endsWith("hello.txt", ".txt"));
    EXPECT_TRUE(endsWith("hello.TXT", ".txt")); // Case insensitive
    EXPECT_FALSE(endsWith("hello.txt", ".jpg"));
    EXPECT_FALSE(endsWith("short", "looooong"));
}

TEST(StringUtilsTest, StartsWith) {
    EXPECT_TRUE(startsWith("hello world", "hello"));
    EXPECT_FALSE(startsWith("hello world", "world"));
    EXPECT_FALSE(startsWith("short", "looooong"));
}

TEST(StringUtilsTest, EqualsIgnoreCase) {
    EXPECT_TRUE(equalsIgnoreCase("Hello", "hello"));
    EXPECT_FALSE(equalsIgnoreCase("Hello", "World"));
    EXPECT_FALSE(equalsIgnoreCase("short", "looooong"));
}

TEST(StringUtilsTest, ContainsIgnoreCase) {
    EXPECT_TRUE(containsIgnoreCase("Hello World", "hello"));
    EXPECT_TRUE(containsIgnoreCase("Hello World", "WORLD"));
    EXPECT_FALSE(containsIgnoreCase("Hello World", "foo"));
    EXPECT_FALSE(containsIgnoreCase("short", "looooong"));
    EXPECT_TRUE(containsIgnoreCase("Anything", "")); // Empty needle -> true
}
