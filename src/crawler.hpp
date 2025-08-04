#pragma once

#include <set>
#include <string>
#include <utility>

std::set<std::pair<std::string, std::string>> crawl_site(const std::string& base_url, int max_depth);
