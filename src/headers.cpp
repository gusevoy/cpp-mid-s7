#include "headers.h"

#include <algorithm>
#include <generator>
#include <iterator>
#include <optional>
#include <ranges>
#include <string_view>
#include <utility>
#include <vector>

using namespace std::string_view_literals;

namespace {

constexpr std::string_view HEADERS_DELIMITER = "\r\n"sv;
constexpr std::string_view HEADER_SEPARATOR = ":"sv;
constexpr std::string_view HOST_HEADER = "Host"sv;
constexpr std::string_view PORT_SEPARATOR = ":"sv;
constexpr std::string_view CONTENTLENGTH_HEADER = "Content-Length"sv;

std::string_view trim_spaces(std::string_view line) {
    auto front = std::find_if(line.begin(), line.end(), [](unsigned char ch) { return !std::isspace(ch); });
    auto back = std::find_if(line.rbegin(), line.rend(), [](unsigned char ch) { return !std::isspace(ch); }).base();
    if (front >= back) {
        return std::string_view{};
    }
    return std::string_view{front, back};
};

std::generator<std::pair<std::string_view, std::string_view>> header_parser(std::string_view req) {
    // clang-format off
    auto header_lines = req
        | std::views::split(HEADERS_DELIMITER)
        | std::views::drop(1)
        | std::views::transform([](auto range) { return std::string_view(range.begin(), range.end()); });
    // clang-format on

    for (auto line : header_lines) {
        // пустая строка - значит уже тело запроса
        if (line.empty())
            break;
        size_t pos = line.find(HEADER_SEPARATOR);
        if (pos == std::string_view::npos)
            continue;
        std::string_view header = trim_spaces(line.substr(0, pos));
        std::string_view value = trim_spaces(line.substr(pos + HEADER_SEPARATOR.size()));
        co_yield {header, value};
    }
}

}  // namespace

using Callback = std::function<void(std::string_view, std::string_view)>;

void iterHeaders(std::string_view req, Callback&& callback) {
    // code here
    auto headers = header_parser(req);
    for (auto header : headers) {
        callback(header.first, header.second);
    }
}

std::pair<std::string, std::string> findHostPort(std::string_view req) {
    // code here
    std::string_view host{};
    auto headers = header_parser(req);
    for (auto header : headers) {
        if (header.first == HOST_HEADER) {
            host = header.second;
            break;
        }
    }
    if (host.empty()) {
        return {"", ""};
    }
    auto pos = host.find(PORT_SEPARATOR);
    if (pos == std::string_view::npos) {
        return {std::string{host}, "80"};
    }
    return {std::string{host.substr(0, pos)}, std::string{host.substr(pos + PORT_SEPARATOR.size())}};
}

std::optional<size_t> findContentLength(std::string_view rsp) {
    // code here
    std::string_view content_length_sv{};
    auto headers = header_parser(rsp);
    for (auto header : headers) {
        if (header.first == CONTENTLENGTH_HEADER) {
            content_length_sv = header.second;
            break;
        }
    }
    if (content_length_sv.empty()) {
        return std::nullopt;
    }
    size_t length{};
    auto result =
        std::from_chars(content_length_sv.data(), content_length_sv.data() + content_length_sv.size(), length);
    if (result.ec == std::errc()) {
        return length;
    }
    return std::nullopt;
}
