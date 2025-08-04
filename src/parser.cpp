#include "parser.hpp"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <regex>
#include <sstream>

static std::string trim_whitespace(const std::string& str) {
    size_t start = str.find_first_not_of(" \t\n\r");

    if (start == std::string::npos) {
        return "";
    }

    size_t end = str.find_last_not_of(" \t\n\r");
    return str.substr(start, end - start + 1);
}

static std::string normalize_whitespace(const std::string& text) {
    std::regex whitespace_regex(R"(\s+)");
    return std::regex_replace(text, whitespace_regex, " ");
}

static std::string extract_body_text(const std::string& html) {
    std::regex body_regex(R"(<body[^>]*>([\s\S]*?)</body>)", std::regex::icase);
    std::smatch match;
    std::string content;

    if (std::regex_search(html, match, body_regex)) {
        content = match[1].str();
    } else {
        content = html;
    }

    // Remove script and style tags completely (including content)
    std::regex script_regex(R"(<script[^>]*>[\s\S]*?</script>)", std::regex::icase);
    content = std::regex_replace(content, script_regex, "");

    std::regex style_regex(R"(<style[^>]*>[\s\S]*?</style>)", std::regex::icase);
    content = std::regex_replace(content, style_regex, "");

    // Remove all HTML tags
    std::regex tag_regex("<[^>]+>");
    content = std::regex_replace(content, tag_regex, " ");

    // Decode common HTML entities
    std::regex entity_regex("&([a-zA-Z]+|#[0-9]+|#x[0-9a-fA-F]+);");
    content = std::regex_replace(content, entity_regex, " ");

    // Normalize and trim whitespace
    content = normalize_whitespace(content);
    content = trim_whitespace(content);

    return content;
}

static std::string extract_title(const std::string& html) {
    std::regex title_regex(R"(<title[^>]*>([\s\S]*?)</title>)", std::regex::icase);
    std::smatch match;
    if (std::regex_search(html, match, title_regex)) {
        std::string title = match[1].str();

        // Remove any HTML tags that might be in the title
        std::regex tag_regex("<[^>]+>");
        title = std::regex_replace(title, tag_regex, "");

        // Decode HTML entities and normalize whitespace
        std::regex entity_regex("&([a-zA-Z]+|#[0-9]+|#x[0-9a-fA-F]+);");
        title = std::regex_replace(title, entity_regex, " ");

        title = normalize_whitespace(title);
        title = trim_whitespace(title);

        return title;
    }
    return "";
}

static std::string to_lowercase(const std::string& str) {
    std::string result = str;
    std::transform(result.begin(), result.end(), result.begin(), ::tolower);
    return result;
}

std::vector<ParsedDocument> parse_documents(const std::set<std::pair<std::string, std::string>>& crawled_pages) {
    std::vector<ParsedDocument> parsed;
    parsed.reserve(crawled_pages.size());

    for (const auto& page_info: crawled_pages) {
        const std::string& url = page_info.first;
        const std::string& path = page_info.second;

        std::ifstream file(path);
        if (!file.is_open()) {
            std::cerr << "[WARN] Could not open file: " << path << std::endl;
            continue;
        }

        std::stringstream buffer;
        buffer << file.rdbuf();
        file.close();

        std::string html = buffer.str();
        if (html.empty()) {
            std::cerr << "[WARN] Empty file: " << path << std::endl;
            continue;
        }

        // Extract content
        std::string body_text = extract_body_text(html);
        std::string title = extract_title(html);

        if (body_text.empty()) {
            std::cerr << "[WARN] No text content extracted from: " << url << std::endl;
        }

        // Tokenize
        std::vector<std::string> tokens;
        std::regex word_regex(R"(\b[a-zA-Z][a-zA-Z0-9]{2,}\b)"); // Start with letter, min 3 chars

        auto words_begin = std::sregex_iterator(body_text.begin(), body_text.end(), word_regex);
        auto words_end = std::sregex_iterator();

        for (auto it = words_begin; it != words_end; ++it) {
            std::string token = to_lowercase(it->str());
            tokens.push_back(token);
        }

        // Create parsed document
        ParsedDocument doc;
        doc.url = url;
        doc.title = title;
        doc.text = body_text;
        doc.tokens = std::move(tokens);

        parsed.push_back(std::move(doc));

        std::cout << "Parsed: " << url << std::endl;
    }

    return parsed;
}
