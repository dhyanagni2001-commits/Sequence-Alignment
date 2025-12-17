// basic.cpp — CSCI 570 Sequence Alignment (Basic DP Version)

#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <algorithm>
#include <iomanip>
#include <cctype>

#include <sys/time.h>
#include <sys/resource.h>

using namespace std;

// -------------------- Cost matrix & helpers --------------------

static const int GAP_PENALTY = 30;

// long totalMemoryKBDP = 0;

// A=0, C=1, G=2, T=3
inline int charIndex(char c) {
    switch (c) {
        case 'A': return 0;
        case 'C': return 1;
        case 'G': return 2;
        case 'T': return 3;
        default:  return -1;
    }
}

// mismatch cost matrix alpha[p][q]
inline int mismatchCost(char a, char b) {
    static const int alpha[4][4] = {
        //   A    C    G    T
        {   0, 110,  48,  94 }, // A
        { 110,   0, 118,  48 }, // C
        {  48, 118,   0, 110 }, // G
        {  94,  48, 110,   0 }  // T
    };
    int i = charIndex(a);
    int j = charIndex(b);
    if (i < 0 || j < 0) {
        return 1000000;
    }
    return alpha[i][j];
}

// -------------------- Memory measurement --------------------

// getrusage() is available on Linux; ru_maxrss is in KB on Linux.
long getTotalMemoryKB() {
    struct rusage usage;
    if (getrusage(RUSAGE_SELF, &usage) == 0) {
        return usage.ru_maxrss; // in KB on Linux
    } else {
        return -1;
    }
}

// -------------------- String generation --------------------

// Check if a token is a non-empty decimal integer (no sign)
bool isNumber(const string &s) {
    if (s.empty()) return false;
    for (char c : s) {
        if (!isdigit(static_cast<unsigned char>(c))) return false;
    }
    return true;
}

// Generate string
string generateString(const string &base, const vector<int> &indices) {
    string s = base;
    for (int idx : indices) {
        if (idx < 0 || idx >= static_cast<int>(s.size())) {
            continue;
        }
        string copy = s;
        s.insert(idx + 1, copy);
    }
    return s;
}

// -------------------- Alignment result struct --------------------

struct AlignmentResult {
    int cost;
    string alignedX;
    string alignedY;
};

// -------------------- Basic DP alignment --------------------

AlignmentResult basicAlignment(const string &X, const string &Y) {
    int m = static_cast<int>(X.size());
    int n = static_cast<int>(Y.size());

    vector<vector<int>> dp(m + 1, vector<int>(n + 1, 0));

    // base cases
    for (int i = 1; i <= m; ++i) {
        dp[i][0] = i * GAP_PENALTY;
    }
    for (int j = 1; j <= n; ++j) {
        dp[0][j] = j * GAP_PENALTY;
    }

    for (int i = 1; i <= m; ++i) {
        for (int j = 1; j <= n; ++j) {
            int costMatch = dp[i - 1][j - 1] + mismatchCost(X[i - 1], Y[j - 1]);
            int costGapX  = dp[i - 1][j]     + GAP_PENALTY; // gap in Y
            int costGapY  = dp[i][j - 1]     + GAP_PENALTY; // gap in X
            dp[i][j] = min({costMatch, costGapX, costGapY});
        }
    }

    string alignedX, alignedY;
    alignedX.reserve(m + n);
    alignedY.reserve(m + n);

    int i = m, j = n;
    while (i > 0 || j > 0) {
        // Case 1: match/mismatch step
        if (i > 0 && j > 0 &&
            dp[i][j] == dp[i - 1][j - 1] + mismatchCost(X[i - 1], Y[j - 1])) {
            alignedX.push_back(X[i - 1]);
            alignedY.push_back(Y[j - 1]);
            --i;
            --j;
        }
        // Case 2: gap in Y
        else if (i > 0 &&
                 dp[i][j] == dp[i - 1][j] + GAP_PENALTY) {
            alignedX.push_back(X[i - 1]);
            alignedY.push_back('_');
            --i;
        }
        // Case 3: gap in X
        else if (j > 0 &&
                 dp[i][j] == dp[i][j - 1] + GAP_PENALTY) {
            alignedX.push_back('_');
            alignedY.push_back(Y[j - 1]);
            --j;
        } else {
            // Fallback (should not really happen if all cases are covered)
            if (i > 0) {
                alignedX.push_back(X[i - 1]);
                alignedY.push_back('_');
                --i;
            } else if (j > 0) {
                alignedX.push_back('_');
                alignedY.push_back(Y[j - 1]);
                --j;
            }
        }
    }

    // long totalMemoryKB = sizeof(dp) * (m + 1) * (n + 1) / 1024;
    // if (totalMemoryKB > totalMemoryKBDP){
    //     totalMemoryKBDP = totalMemoryKB;
    // }

    // Backtracking produced them in reverse order
    reverse(alignedX.begin(), alignedX.end());
    reverse(alignedY.begin(), alignedY.end());

    AlignmentResult res;
    res.cost = dp[m][n];
    res.alignedX = alignedX;
    res.alignedY = alignedY;
    return res;
}

// -------------------- Main: glue everything together --------------------

int main(int argc, char *argv[]) {
    if (argc < 3) {
        return 1;
    }

    string inputPath  = argv[1];
    string outputPath = argv[2];

    ifstream fin(inputPath);
    if (!fin) {
        return 1;
    }

    // Read all tokens from input file
    vector<string> tokens;
    string tok;
    while (fin >> tok) {
        tokens.push_back(tok);
    }
    fin.close();

    if (tokens.size() < 2) {
        return 1;
    }

    string s0 = tokens[0];
    vector<int> sIndices;
    size_t idx = 1;

    while (idx < tokens.size() && isNumber(tokens[idx])) {
        sIndices.push_back(stoi(tokens[idx]));
        ++idx;
    }

    if (idx >= tokens.size()) {
        return 1;
    }

    string t0 = tokens[idx++];
    vector<int> tIndices;
    while (idx < tokens.size()) {
        if (isNumber(tokens[idx])) {
            tIndices.push_back(stoi(tokens[idx]));
        }
        ++idx;
    }

    // Generate strings
    string s = generateString(s0, sIndices);
    string t = generateString(t0, tIndices);

    // Time + cost measurement
    struct timeval begin, end;
    gettimeofday(&begin, nullptr);

    AlignmentResult result = basicAlignment(s, t);

    long totalMemoryKB = getTotalMemoryKB();

    gettimeofday(&end, nullptr);
    long seconds      = end.tv_sec  - begin.tv_sec;
    long microseconds = end.tv_usec - begin.tv_usec;
    double totalTimeMs = seconds * 1000.0 + microseconds / 1000.0;

    // Write output file: 5 lines
    ofstream fout(outputPath);
    if (!fout) {
        return 1;
    }

    fout << result.cost << "\n";
    fout << result.alignedX << "\n";
    fout << result.alignedY << "\n";

    fout << fixed << setprecision(2) << totalTimeMs << "\n";
    fout << fixed << setprecision(2) << static_cast<double>(totalMemoryKB) << "\n";

    fout.close();
    return 0;
}