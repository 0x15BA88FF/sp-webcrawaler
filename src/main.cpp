#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <regex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

using namespace std;

// Simple document structure
struct Document {
    int doc_id;
    string url;
    string title;
    string content;
    vector<string> keywords;
    int word_count;

    Document(int id, const string& u, const string& t, const string& c): doc_id(id), url(u), title(t), content(c), word_count(0) {}
};

// Inverted index: word -> list of (document_id, frequency, positions)
struct PostingEntry {
    int doc_id;
    int frequency;
    vector<int> positions;     // Word positions in document
    double tf_idf_score = 0.0; // Term frequency-inverse document frequency

    PostingEntry(int id, int freq): doc_id(id), frequency(freq) {}
};

class SearchIndex {
private:
    vector<Document> documents;
    unordered_map<string, vector<PostingEntry>> inverted_index;
    unordered_set<string> stop_words;
    int total_documents = 0;

public:
    SearchIndex() {
        // common stop words
        stop_words = { "the",  "a",  "an",   "and",  "or",  "but", "in", "on",   "at",  "to",   "for",   "of",    "with",   "by",  "is",    "are", "was",
                       "were", "be", "been", "have", "has", "had", "do", "does", "did", "will", "would", "could", "should", "may", "might", "must" };
    }

    // Text preprocessing
    vector<string> tokenize_and_clean(const string& text) {
        vector<string> tokens;
        string lower_text = text;

        // Convert to lowercase
        transform(lower_text.begin(), lower_text.end(), lower_text.begin(), ::tolower);

        // Remove HTML tags (simple approach)
        regex html_tags("<[^>]*>");
        lower_text = regex_replace(lower_text, html_tags, " ");

        // Extract words (alphanumeric + basic punctuation handling)
        regex word_regex("[a-zA-Z][a-zA-Z0-9]*");
        sregex_iterator words_begin(lower_text.begin(), lower_text.end(), word_regex);
        sregex_iterator words_end;

        for (sregex_iterator i = words_begin; i != words_end; ++i) {
            string word = (*i).str();

            // Skip stop words and very short words
            if (stop_words.find(word) == stop_words.end() && word.length() > 2) {
                tokens.push_back(word);
            }
        }

        return tokens;
    }

    // Add document to index
    void add_document(const string& url, const string& title, const string& content) {
        int doc_id = total_documents++;
        Document doc(doc_id, url, title, content);

        // Combine title and content for indexing (title gets higher weight)
        string full_text = title + " " + title + " " + content; // Title appears twice for weight
        vector<string> tokens = tokenize_and_clean(full_text);

        doc.word_count = tokens.size();

        // Count word frequencies and positions
        unordered_map<string, vector<int>> word_positions;
        for (int pos = 0; pos < tokens.size(); pos++) {
            word_positions[tokens[pos]].push_back(pos);
        }

        // Add to inverted index
        for (const auto& pair: word_positions) {
            const string& word = pair.first;
            const vector<int>& positions = pair.second;

            // Create posting entry
            PostingEntry entry(doc_id, positions.size());
            entry.positions = positions;

            inverted_index[word].push_back(entry);
        }

        documents.push_back(doc);
    }

    // Calculate TF-IDF scores
    void calculate_tf_idf() {
        for (auto& pair: inverted_index) {
            const string& term = pair.first;
            vector<PostingEntry>& postings = pair.second;

            // Calculate IDF: log(total_docs / docs_containing_term)
            double idf = std::log(static_cast<double>(total_documents) / postings.size());

            for (PostingEntry& entry: postings) {
                // Calculate TF: frequency / total_words_in_doc
                double tf = static_cast<double>(entry.frequency) / documents[entry.doc_id].word_count;

                // TF-IDF score
                entry.tf_idf_score = tf * idf;
            }
        }
    }

    // Search function
    vector<pair<int, double>> search(const string& query, int max_results = 10) {
        vector<string> query_terms = tokenize_and_clean(query);
        unordered_map<int, double> doc_scores;

        // For each query term
        for (const string& term: query_terms) {
            if (inverted_index.find(term) != inverted_index.end()) {
                const vector<PostingEntry>& postings = inverted_index[term];

                for (const PostingEntry& entry: postings) {
                    doc_scores[entry.doc_id] += entry.tf_idf_score;
                }
            }
        }

        // Convert to vector and sort by score
        vector<pair<int, double>> results;
        for (const auto& pair: doc_scores) {
            results.push_back({ pair.first, pair.second });
        }

        sort(results.begin(), results.end(), [](const pair<int, double>& a, const pair<int, double>& b) {
            return a.second > b.second; // Sort by score descending
        });

        // Return top results
        if (results.size() > max_results) {
            results.resize(max_results);
        }

        return results;
    }

    // Display search results
    void display_results(const vector<pair<int, double>>& results) {
        cout << "Search Results:" << endl;
        cout << "===============" << endl;

        for (const auto& result: results) {
            int doc_id = result.first;
            double score = result.second;
            const Document& doc = documents[doc_id];

            cout << "Score: " << score << endl;
            cout << "URL: " << doc.url << endl;
            cout << "Title: " << doc.title << endl;
            cout << "Content preview: " << doc.content.substr(0, 200) << "..." << endl;
            cout << "---" << endl;
        }
    }

    // Save index to file (simplified)
    void save_index(const string& filename) {
        ofstream file(filename);
        file << "DOCUMENTS:" << endl;
        for (const Document& doc: documents) {
            file << doc.doc_id << "|" << doc.url << "|" << doc.title << "|" << doc.content << endl;
        }

        file << "INDEX:" << endl;
        for (const auto& pair: inverted_index) {
            file << pair.first << ":";
            for (const PostingEntry& entry: pair.second) {
                file << entry.doc_id << "," << entry.frequency << "," << entry.tf_idf_score << ";";
            }
            file << endl;
        }
        file.close();
    }

    // Print index statistics
    void print_stats() {
        cout << "Index Statistics:" << endl;
        cout << "Total documents: " << total_documents << endl;
        cout << "Unique terms: " << inverted_index.size() << endl;

        // Find most common terms
        vector<pair<string, int>> term_counts;
        for (const auto& pair: inverted_index) {
            term_counts.push_back({ pair.first, pair.second.size() });
        }

        sort(term_counts.begin(), term_counts.end(), [](const pair<string, int>& a, const pair<string, int>& b) { return a.second > b.second; });

        cout << "Most common terms:" << endl;
        for (int i = 0; i < min(10, static_cast<int>(term_counts.size())); i++) {
            cout << "  " << term_counts[i].first << ": " << term_counts[i].second << " documents" << endl;
        }
    }
};

// Example usage
int main() {
    SearchIndex index;

    // Simulate adding crawled documents
    index.add_document(
        "http://example.com/page1",
        "Introduction to Machine Learning",
        "Machine learning is a subset of artificial intelligence that enables computers to learn and improve from experience without being explicitly programmed."
    );

    index.add_document(
        "http://example.com/page2",
        "Deep Learning Fundamentals",
        "Deep learning uses neural networks with multiple layers to model and understand complex patterns in data. It's widely used in image recognition and natural language processing."
    );

    index.add_document(
        "http://example.com/page3",
        "Web Crawling Techniques",
        "Web crawling involves systematically browsing the web to index content. Crawlers follow links and extract data for search engines and data analysis."
    );

    index.add_document(
        "http://example.com/page4",
        "Natural Language Processing",
        "Natural language processing combines computational linguistics with machine learning to help computers understand, interpret and generate human language."
    );

    // Calculate TF-IDF scores
    index.calculate_tf_idf();

    // Print statistics
    index.print_stats();
    cout << endl;

    // Perform searches
    cout << "=== Search: 'machine learning' ===" << endl;
    auto results1 = index.search("machine learning");
    index.display_results(results1);
    cout << endl;

    cout << "=== Search: 'web crawling' ===" << endl;
    auto results2 = index.search("web crawling");
    index.display_results(results2);
    cout << endl;

    cout << "=== Search: 'neural networks' ===" << endl;
    auto results3 = index.search("neural networks");
    index.display_results(results3);
    cout << endl;

    // Save index
    index.save_index("search_index.txt");
    cout << "Index saved to search_index.txt" << endl;

    return 0;
}
