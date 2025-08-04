#include "crawler.hpp"
#include "utils/url.hpp"

#include <chrono>
#include <curl/curl.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <queue>
#include <regex>
#include <set>
#include <thread>

namespace fs = std::filesystem;

static size_t write_callback(void* contents, size_t size, size_t nmemb, void* userp) {
    ((std::string*)userp)->append((char*)contents, size * nmemb);
    return size * nmemb;
}

static std::string fetch_url(const std::string& url) {
    CURL* curl = curl_easy_init();
    std::string data;

    if (curl != nullptr) {
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_USERAGENT, "quire/1.0");
        curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
        curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L);
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &data);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L);

        CURLcode res = curl_easy_perform(curl);

        if (res != CURLE_OK) {
            std::cerr << "curl error: " << curl_easy_strerror(res) << "\n";
        }

        curl_easy_cleanup(curl);
    }

    return data;
}

static bool is_html_path(const std::string& url) {
    std::regex allowed(R"(\.html?$|\.xhtml$|[^\.]+$)", std::regex::icase);
    return std::regex_search(url, allowed);
}

static std::string sanitize_filename(const std::string& url) {
    std::hash<std::string> hasher;
    return std::to_string(hasher(url)) + ".html";
}

static std::string save_html(const std::string& url, const std::string& html) {
    fs::create_directories("data/pages");
    std::string filename = sanitize_filename(url);
    std::string full_path = "data/pages/" + filename;
    std::ofstream out(full_path);
    out << html;
    return full_path;
}

static std::vector<std::string> extract_links(const std::string& html, const std::string& base_url) {
    std::vector<std::string> links;
    std::regex href_regex(R"(<a\s+(?:[^>]*?\s+)?href=\"([^\"#]+)\")", std::regex::icase);
    std::smatch match;

    auto begin = html.cbegin();
    auto end = html.cend();

    while (std::regex_search(begin, end, match, href_regex)) {
        std::string href = resolve_url(base_url, match[1].str());

        if (is_html_path(href)) {
            links.push_back(href);
        }

        begin = match.suffix().first;
    }
    return links;
}

std::set<std::pair<std::string, std::string>> crawl_site(const std::string& base_url, int max_depth) {
    std::set<std::string> visited;
    std::set<std::pair<std::string, std::string>> results;
    std::queue<std::pair<std::string, int>> q;

    q.push({ base_url, 0 });
    visited.insert(base_url);

    while (!q.empty()) {
        auto [url, depth] = q.front();
        q.pop();

        if (depth > max_depth) {
            continue;
        }

        std::cout << "Crawling: " << url << " at depth " << depth << "\n";
        std::string html = fetch_url(url);

        if (html.empty()) {
            continue;
        }

        std::string saved_path = save_html(url, html);
        results.insert({ url, saved_path });

        auto links = extract_links(html, url);
        for (const auto& link: links) {
            if (visited.count(link) == 0) {
                visited.insert(link);
                q.push({ link, depth + 1 });
            }
        }

        std::this_thread::sleep_for(std::chrono::seconds(2));
    }

    return results;
}
