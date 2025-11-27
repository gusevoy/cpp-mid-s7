#include "headers.h"

#include <algorithm>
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

std::optional<std::string_view> get_header(std::string_view header_name, std::string_view req) {
    auto begin_pos = req.find(header_name);
    if (begin_pos == std::string_view::npos) {
        return std::nullopt;
    }
    begin_pos = req.find(HEADER_SEPARATOR, begin_pos);
    if (begin_pos == std::string_view::npos) {
        return std::nullopt;
    }
    auto end_pos = begin_pos + HEADER_SEPARATOR.size();
    end_pos = req.find(HEADERS_DELIMITER, end_pos);
    if (end_pos == std::string_view::npos) {
        return std::nullopt;
    }
    return trim_spaces(req.substr(begin_pos, end_pos));
}

}  // namespace

using Callback = std::function<void(std::string_view, std::string_view)>;

void iterHeaders(std::string_view req, Callback&& callback) {
    // code here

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
        std::string_view header = line.substr(0, pos);
        std::string_view value = line.substr(pos + HEADER_SEPARATOR.size());
        callback(trim_spaces(header), trim_spaces(value));
    }
}

std::pair<std::string, std::string> findHostPort(std::string_view req) {
    // code here
    auto host = get_header(HOST_HEADER, req);
    if (!host.has_value()) {
        return {"", ""};
    }
    auto pos = host->find(PORT_SEPARATOR);
    if (pos == std::string_view::npos) {
        return {std::string{host.value()}, "80"};
    }
    return {std::string{host->substr(0, pos)}, std::string{host->substr(pos + PORT_SEPARATOR.size())}};
}

std::optional<size_t> findContentLength(std::string_view rsp) {
    // code here
    auto content_length = get_header(HOST_HEADER, rsp);
}
