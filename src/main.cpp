#include "crawler.hpp"
#include "indexer.hpp"
#include "parser.hpp"
#include "search.hpp"

#include <iostream>
#include <string>
#include <vector>

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage:\n"
                  << "  quire crawl <url1> [url2 ...]\n"
                  << "  quire search\n";
        return 1;
    }

    std::string command = argv[1];

    if (command == "crawl") {
        if (argc < 3) {
            std::cerr << "Usage: quire crawl <url1> [url2 ...]\n";
            return 1;
        }

        std::set<std::pair<std::string, std::string>> all_pages;
        int default_depth = 3;

        for (int i = 2; i < argc; ++i) {
            std::string base_url = argv[i];
            std::cout << "Starting crawl from " << base_url << "\n";
            auto pages = crawl_site(base_url, default_depth);
            std::cout << "Crawled " << pages.size() << " pages from " << base_url << "\n";
            all_pages.insert(pages.begin(), pages.end());
        }

        std::cout << "Total unique pages: " << all_pages.size() << "\n";

        std::cout << "Starting document parsing...\n";
        auto documents = parse_documents(all_pages);
        std::cout << "Parsed " << documents.size() << " documents.\n";

        std::cout << "Building search index...\n";
        Indexer indexer;
        indexer.build_index(documents);
        indexer.save_to_file("data/index.json");
    } else if (command == "search") {
        std::string query;
        std::cout << "Enter search query: ";
        std::getline(std::cin, query);
        search_index("data/index.json", query);

    } else {
        std::cerr << "Unknown command: " << command << "\n";
        return 1;
    }

    return 0;
}
