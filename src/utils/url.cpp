#include "url.hpp"

#include <cassert>
#include <regex>
#include <string>

static std::string get_base_origin(const std::string& url) {
    std::regex base_re(R"(^(https?:\/\/[^\/]+))", std::regex::icase);
    std::smatch match;
    if (std::regex_search(url, match, base_re)) {
        return match[1];
    }
    return "";
}

static std::string get_base_path(const std::string& url) {
    auto pos = url.rfind('/');
    if (pos != std::string::npos && url.find("http") == 0) {
        return url.substr(0, pos + 1); // include the slash
    }
    return url;
}

std::string resolve_url(const std::string& base_url, const std::string& href) {
    if (href.find("http://") == 0 || href.find("https://") == 0) {
        return href; // already absolute
    }

    if (href.find("//") == 0) {
        // Protocol-relative (e.g., //example.com/page)
        std::string scheme = base_url.substr(0, base_url.find(':'));
        return scheme + ":" + href;
    }

    if (href.find('/') == 0) {
        // Root-relative path
        std::string origin = get_base_origin(base_url);
        return origin + href;
    }

    // Relative path
    std::string base_path = get_base_path(base_url);
    return base_path + href;
}
