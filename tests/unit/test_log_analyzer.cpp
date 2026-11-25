#include "log_analyzer.h"

#include <gtest/gtest.h>

TEST(LogAnalyzer, CountsSampleLog) {
    LogCounts counts{};

    ASSERT_EQ(log_analyzer_count_file("tests/unit/fixtures/sample.log", &counts), 0);
    EXPECT_EQ(counts.info, 3u);
    EXPECT_EQ(counts.warn, 2u);
    EXPECT_EQ(counts.error, 2u);
    EXPECT_EQ(counts.malformed, 2u);
}

TEST(LogAnalyzer, CountsEmptyFile) {
    LogCounts counts{};

    ASSERT_EQ(log_analyzer_count_file("tests/unit/fixtures/empty.log", &counts), 0);
    EXPECT_EQ(counts.info, 0u);
    EXPECT_EQ(counts.warn, 0u);
    EXPECT_EQ(counts.error, 0u);
    EXPECT_EQ(counts.malformed, 0u);
}

TEST(LogAnalyzer, MissingFileReturnsError) {
    LogCounts counts{};

    EXPECT_EQ(log_analyzer_count_file("tests/unit/fixtures/does-not-exist.log", &counts), 1);
}
