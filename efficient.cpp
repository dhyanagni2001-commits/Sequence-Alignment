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

// double totalMemoryKBDP = 0.0;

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
        // Insert a copy of base at right of idx
        if (idx < 0 || idx >= static_cast<int>(s.size())) {
            continue;
        }
        string copy = s;
        s.insert(idx + 1, copy);
    }
    return s;
}

// -------------------- Alignment result struct --------------------

struct Result {
    string alignedX;
    string alignedY;
    int cost;
};

// -------------------- Basic DP alignment --------------------
int minCost(char a, char b) {
    if (a == b) return 0;

    switch (a) {
    case 'A':
        if (b == 'C') return 110;
        if (b == 'G') return 48;
        if (b == 'T') return 94;
        break;
    case 'C':
        if (b == 'A') return 110;
        if (b == 'G') return 118;
        if (b == 'T') return 48;
        break;
    case 'G':
        if (b == 'A') return 48;
        if (b == 'C') return 118;
        if (b == 'T') return 110;
        break;
    case 'T':
        if (b == 'A') return 94;
        if (b == 'C') return 48;
        if (b == 'G') return 110;
        break;
    }

    return 0;
}

// DP
Result DP(const string &X, const string &Y, int delta) {
    int m = X.size(), n = Y.size();
    vector<vector<int>> dp(m+1, vector<int>(n+1));

    // base
    for (int i = 0; i <= m; i++) dp[i][0] = (int)i * delta;
    for (int j = 0; j <= n; j++) dp[0][j] = (int)j * delta;

    for (int i = 1; i <= m; i++) {
        for (int j = 1; j <= n; j++) {
            int d1 = dp[i-1][j-1] + minCost(X[i-1], Y[j-1]);
            int d2 = dp[i-1][j]   + delta;
            int d3 = dp[i][j-1]   + delta;
            dp[i][j] = min(d1, min(d2, d3));
        }
    }

    // top-down
    string alignedX, alignedY;
    int i = m, j = n;
    while (i > 0 || j > 0) {
        if (i>0 && j>0 &&
            dp[i][j] == dp[i-1][j-1] + minCost(X[i-1], Y[j-1])) {
            alignedX.push_back(X[i-1]);
            alignedY.push_back(Y[j-1]);
            i--; j--;
        }
        else if (i>0 && dp[i][j] == dp[i-1][j] + delta) {
            alignedX.push_back(X[i-1]);
            alignedY.push_back('_');
            i--;
        }
        else {
            alignedX.push_back('_');
            alignedY.push_back(Y[j-1]);
            j--;
        }
    }

    reverse(alignedX.begin(), alignedX.end());
    reverse(alignedY.begin(), alignedY.end());

    // return alignment and cost
    Result res;
    res.alignedX = alignedX;
    res.alignedY = alignedY;
    // int cost = 0;
    // for (int i = 0; i < res.alignedX.size(); i++) {
    //     if (res.alignedX[i] == '_' || res.alignedY[i] == '_') cost += delta;
    //     else cost += minCost(res.alignedX[i], res.alignedY[i]);
    // }
    res.cost = dp[m][n];
    return res;
}

//compute the last row of the DP table (forward direction)
vector<int> computeLastRow(const string& X, int xStart, int xEnd, const string& Y, int yStart, int yEnd, int delta)
{
    int m = xEnd - xStart;
    int n = yEnd - yStart;

    vector<int> pre(n + 1);
    vector<int> cur(n + 1);

    for (int j = 0; j <= n; j++) {
        pre[j] = j * delta;
    }

    for (int i = 1; i <= m; ++i) {

        cur[0] = i * delta;

        for (int j = 1; j <= n; ++j) {

            int costMatch = pre[j - 1] + minCost(X[xStart + i - 1], Y[yStart + j - 1]);
            int costX = pre[j] + delta;
            int costY = cur[j - 1] + delta;

            cur[j] = min({ costMatch,costX,costY });
        }

        swap(pre, cur);
    }

    return pre;
}

// last two row (reverse, reverse strings, compute forward, then reverse result interpretation)
vector<int> computeLastRowBackward(const string& X, int xStart, int xEnd, const string& Y, int yStart, int yEnd, int delta)
{
    int m = xEnd - xStart;
    int n = yEnd - yStart;

    vector<int> pre(n + 1);
    vector<int> cur(n + 1);

    for (int j = 0; j <= n; j++) {
        pre[j] = j * delta;
    }

    for (int i = 1; i <= m; ++i) {
        cur[0] = i * delta;

        for (int j = 1; j <= n; ++j) {
            int costMatch = pre[j - 1] + minCost(X[xEnd - i], Y[yEnd - j]);
            int costX = pre[j] + delta;
            int costY = cur[j - 1] + delta;

            cur[j] = min({ costMatch, costX, costY });
        }

        swap(pre, cur);
    }

    // The result needs to be interpreted in reverse: result[i] for reversed strings
    // corresponds to result[n-i] for original strings
    // But we return it as-is since we'll use costRrev[n-i] in the calling code
    // double totalMemoryKB = 2.0 * sizeof(int) * (n + 1) / 1024.0;
    // if (totalMemoryKB > totalMemoryKBDP) {
    //     totalMemoryKBDP = totalMemoryKB;
    // }

    return pre;
}

// Hirschberg algorithm with index instead of substring
Result hirschberg(const string& X, int xStart, int xEnd, const string& Y, int yStart, int yEnd, int delta) {
    int m = xEnd - xStart;
    int n = yEnd - yStart;

    if (m == 0) {
        string a(n, '_');
        string b;
        b.reserve(n);
        for (int i = yStart; i < yEnd; i++) {
            b += Y[i];
        }
        return { a, b, delta*n };
    }

    if (n == 0) {
        string a;
        a.reserve(m);
        for (int i = xStart; i < xEnd; i++) {
            a += X[i];
        }
        string b(m, '_');
        return { a, b, delta*m };
    }

    if (m == 1 || n == 1) {
        string X_sub = X.substr(xStart, m);
        string Y_sub = Y.substr(yStart, n);
        return DP(X_sub, Y_sub, delta);
    }

    int mid = m / 2;
    int xMid = xStart + mid;

    // Compute the left score (forward)
    vector<int> costL = computeLastRow(X, xStart, xMid, Y, yStart, yEnd, delta);

    // Compute the right cost (backward, no string reversal)
    vector<int> costRrev = computeLastRowBackward(X, xMid, xEnd, Y, yStart, yEnd, delta);

    // Find the best split index
    int best = 2147483647;
    int bestI = 0;
    for (int i = 0; i <= n; i++) {
        int cost = costL[i] + costRrev[n - i];
        if (cost < best) {
            best = cost;
            bestI = i;
        }
    }

    int yMid = yStart + bestI;

    Result left = hirschberg(X, xStart, xMid, Y, yStart, yMid, delta);
    Result right = hirschberg(X, xMid, xEnd, Y, yMid, yEnd, delta);

    // Get result
    Result res;
    res.alignedX.reserve(left.alignedX.size() + right.alignedX.size());
    res.alignedX = left.alignedX;
    res.alignedX += right.alignedX;
    
    res.alignedY.reserve(left.alignedY.size() + right.alignedY.size());
    res.alignedY = left.alignedY;
    res.alignedY += right.alignedY;
    
    res.cost = left.cost + right.cost;
    return res;
}

// Wrapper function for backward compatibility
Result hirschberg_temp(const string& X, const string& Y, int delta) {
    return hirschberg(X, 0, X.size(), Y, 0, Y.size(), delta);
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

    // Time + memory measurement
    struct timeval begin, end;
    gettimeofday(&begin, nullptr);

    Result result = hirschberg_temp(s, t, GAP_PENALTY);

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
    fout << fixed << setprecision(2) << totalMemoryKB << "\n";

    fout.close();
    return 0;
}