#include <algorithm>
#include <cstdio>
#include <fstream>
#include <string>
#include <unordered_map>
#include <vector>

int main(int argc, char **argv) {
    if (argc != 2)
        return 1;
    std::ifstream input(argv[1], std::ios::binary);
    if (!input)
        return 1;

    std::unordered_map<std::string, size_t> counts;
    std::string window;
    char ch;
    while (input.get(ch)) {
        if (ch < 'a' || ch > 'z') {
            window.clear();
            continue;
        }
        if (window.size() == 4)
            window.erase(0, 1);
        window += ch;
        for (size_t n = 2; n <= window.size(); ++n)
            ++counts[window.substr(window.size() - n)];
    }

    std::vector<std::pair<std::string, size_t>> words(counts.begin(), counts.end());
    std::sort(words.begin(), words.end(), [](const auto &a, const auto &b) {
        return a.second != b.second ? a.second > b.second : a.first < b.first;
    });
    for (size_t i = 0; i < words.size() && i < 256; ++i)
        printf("%3zu: %6s\t\t%zu\n", i, words[i].first.c_str(), words[i].second);
    for (size_t i = 0; i < words.size() && i < 122; ++i)
        printf("%s\"%s\", ", i % 6 ? "" : "\n", words[i].first.c_str());
    puts("");
    return input.bad() ? 1 : 0;
}
