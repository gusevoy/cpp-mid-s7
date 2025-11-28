#include "headers.h"
#include <gtest/gtest.h>
#include <string_view>
#include <utility>

using namespace std::string_view_literals;
using namespace std::string_literals;

TEST(iterHeaders, Empty) {
    // code here
    const auto req = ""sv;

    int count = 0;
    auto test = [&count](auto...) { ++count; };
    iterHeaders(req, test);

    EXPECT_EQ(count, 0);
}

TEST(iterHeaders, SkipRequestLine) {
    // code here
    const auto req = "HTTP/1.1 200 OK\r\n\r\n"sv;

    int count = 0;
    auto test = [&count](auto...) { ++count; };
    iterHeaders(req, test);

    EXPECT_EQ(count, 0);
}

TEST(iterHeaders, SingleHeader) {
    // code here
    const auto req = "HTTP/1.1 200 OK\r\nHost: test.com\r\n\r\n"sv;

    int count = 0;
    std::string_view last_header, last_value;
    auto test = [&count, &last_header, &last_value](std::string_view header, std::string_view value) {
        ++count;
        last_header = header;
        last_value = value;
    };
    iterHeaders(req, test);

    EXPECT_EQ(count, 1);
    EXPECT_EQ(last_header, "Host"sv);
    EXPECT_EQ(last_value, "test.com"sv);
}

TEST(iterHeaders, MultipleHeaders) {
    // code here
    const auto req = "HTTP/1.1 200 OK\r\nHost: test.com\r\nContent-Length: 20\r\n\r\n"sv;

    int count = 0;
    std::string_view last_header, last_value;
    auto test = [&count, &last_header, &last_value](std::string_view header, std::string_view value) {
        ++count;
        last_header = header;
        last_value = value;
    };
    iterHeaders(req, test);

    EXPECT_EQ(count, 2);
    EXPECT_EQ(last_header, "Content-Length"sv);
    EXPECT_EQ(last_value, "20"sv);
}

TEST(iterHeaders, MultipleSameHeaders) {
    // code here
    const auto req = "HTTP/1.1 200 OK\r\nHost: test.com\r\nContent-Length: 20\r\nHost: test2.com\r\n\r\n"sv;

    int count = 0;
    std::string_view last_header, last_value;
    auto test = [&count, &last_header, &last_value](std::string_view header, std::string_view value) {
        ++count;
        last_header = header;
        last_value = value;
    };
    iterHeaders(req, test);

    EXPECT_EQ(count, 3);
    EXPECT_EQ(last_header, "Host"sv);
    EXPECT_EQ(last_value, "test2.com"sv);
}

TEST(findHostPort, Simple) {
    // code here
    const auto req1 = "HTTP/1.1 200 OK\r\nHost: test.com\r\nContent-Length: 20\r\n\r\n"sv;
    auto expected1 = std::make_pair("test.com"sv, "80"sv);
    auto actual1 = findHostPort(req1);
    EXPECT_EQ(expected1, actual1);

    const auto req2 = "HTTP/1.1 200 OK\r\nHost: test.com:3333\r\nContent-Length: 20\r\n\r\n"sv;
    auto expected2 = std::make_pair("test.com"sv, "3333"sv);
    auto actual2 = findHostPort(req2);
    EXPECT_EQ(expected2, actual2);
}

TEST(findHostPort, NoHost) {
    // code here
    const auto req = "HTTP/1.1 200 OK\r\nContent-Length: 20\r\n\r\n"sv;
    auto expected = std::make_pair(""sv, ""sv);
    auto actual = findHostPort(req);
    EXPECT_EQ(expected, actual);
}

TEST(findContentLength, Simple) {
    // code here
    const auto req = "HTTP/1.1 200 OK\r\nHost: test.com\r\nContent-Length: 20\r\n\r\n"sv;
    auto expected = 20;
    auto actual = findContentLength(req);
    EXPECT_TRUE(actual.has_value());
    EXPECT_EQ(expected, actual.value());
}

TEST(findContentLength, NoContentLength) {
    // code here
    const auto req = "HTTP/1.1 200 OK\r\nHost: test.com\r\n\r\n"sv;
    auto actual = findContentLength(req);
    EXPECT_FALSE(actual.has_value());
}
