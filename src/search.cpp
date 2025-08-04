#include "search.hpp"
#include "../include/json.hpp"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>
#include <unordered_map>

using json = nlohmann::json;

struct SearchResult {
    std::string url;
    std::string title;
    int score;

    bool operator<(const SearchResult& other) const {
        return score > other.score; // higher scores first
    }
};

void search_index(const std::string& index_path, const std::string& query) {
    std::ifstream in(index_path);
    if (!in.is_open()) {
        std::cerr << "[ERROR] Failed to open index file: " << index_path << "\n";
        return;
    }

    json index;
    in >> index;

    std::unordered_map<std::string, SearchResult> results;

    std::istringstream ss(query);
    std::string word;
    while (ss >> word) {
        auto it = index.find(word);
        if (it != index.end()) {
            for (const auto& entry: it.value()) {
                const std::string& url = entry["url"];
                const std::string& title = entry["title"];
                int freq = entry["frequency"];

                auto& result = results[url];
                result.url = url;
                result.title = title;
                result.score += freq;
            }
        }
    }

    std::vector<SearchResult> sorted_results;
    for (const auto& [_, result]: results) {
        sorted_results.push_back(result);
    }
    std::sort(sorted_results.begin(), sorted_results.end());

    if (sorted_results.empty()) {
        std::cout << "No results found for: " << query << "\n";
        return;
    }

    std::cout << "\nSearch results for: \"" << query << "\"\n";
    for (const auto& res: sorted_results) {
        std::cout << "- " << res.title << " (" << res.url << ") [Score: " << res.score << "]\n";
    }
}
