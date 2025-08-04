#pragma once

#include "parser.hpp"
#include <string>
#include <unordered_map>
#include <vector>

struct IndexedEntry {
    std::string url;
    std::string title;
    int frequency;
};

class Indexer {
public:
    void build_index(const std::vector<ParsedDocument>& documents);
    void save_to_file(const std::string& filepath) const;

private:
    std::unordered_map<std::string, std::vector<IndexedEntry>> index;
};
