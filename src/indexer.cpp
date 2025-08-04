#include "indexer.hpp"
#include "../include/json.hpp"
#include <fstream>
#include <iostream>

using json = nlohmann::json;

void Indexer::build_index(const std::vector<ParsedDocument>& documents) {
    for (const auto& doc: documents) {
        std::unordered_map<std::string, int> freq;
        for (const auto& token: doc.tokens) {
            freq[token]++;
        }

        for (const auto& [word, count]: freq) {
            index[word].push_back({ doc.url, doc.title, count });
        }

        std::cout << "Indexed: " << doc.url << " (" << doc.tokens.size() << " tokens)\n";
    }
}

void Indexer::save_to_file(const std::string& filepath) const {
    json output;

    for (const auto& [word, entries]: index) {
        for (const auto& entry: entries) {
            output[word].push_back({ { "url", entry.url }, { "title", entry.title }, { "frequency", entry.frequency } });
        }
    }

    std::ofstream out(filepath);
    if (out) {
        out << output.dump(2);
        std::cout << "Index saved to: " << filepath << "\n";
    } else {
        std::cerr << "Failed to write index to: " << filepath << "\n";
    }
}
