#pragma once

#include <set>
#include <string>
#include <utility>
#include <vector>

struct ParsedDocument {
    std::string url;
    std::string title;
    std::string text;
    std::vector<std::string> tokens;
};

std::vector<ParsedDocument> parse_documents(const std::set<std::pair<std::string, std::string>>& crawled_pages);
