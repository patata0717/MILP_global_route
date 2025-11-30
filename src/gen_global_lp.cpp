// src/gen_global_lp.cpp
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <cstdlib>
#include <cctype>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <algorithm>

using namespace std;

struct Edge {
    int x1, y1, x2, y2;
    string name; // e.g., "00_10"
};

struct Pattern {
    string filename;
    int wire;
    vector<int> edges; // indices into global edges[]
};

static string trim(const string &s) {
    size_t b = s.find_first_not_of(" \t\r\n");
    if (b == string::npos) return "";
    size_t e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

static string coordCode(int x, int y) {
    // assumes 0..9; that's fine for your toy grids
    string s(2, '0');
    s[0] = char('0' + x);
    s[1] = char('0' + y);
    return s;
}

// Parse testcase: GridMap, routing_capacity, num_of_nets
// We don't *need* pin locations here, so we skip parsing nets.
static bool parseTestcaseHeader(const string &testcaseName,
                                int &rows, int &cols,
                                int &capacity,
                                int &numNets)
{
    string path = "testcase/" + testcaseName + ".txt";
    ifstream fin(path.c_str());
    if (!fin) {
        cerr << "[ERROR] Cannot open testcase file " << path << "\n";
        return false;
    }

    rows = cols = capacity = numNets = 0;
    string line;
    while (getline(fin, line)) {
        string s = trim(line);
        if (s.empty()) continue;
        if (s[0] == '#' || (s.size() >= 2 && s[0] == '/' && s[1] == '/')) continue;

        if (s.find("GridMap") == 0) {
            istringstream iss(s);
            string tag;
            iss >> tag >> rows >> cols;
        } else if (s.find("routing_capacity") == 0) {
            istringstream iss(s);
            string tag;
            iss >> tag >> capacity;
        } else if (s.find("num_of_nets") == 0) {
            istringstream iss(s);
            string tag;
            iss >> tag >> numNets;
        }
    }

    if (rows <= 0 || cols <= 0) {
        cerr << "[ERROR] Invalid GridMap in " << path << "\n";
        return false;
    }
    if (capacity <= 0) {
        cerr << "[ERROR] Invalid routing_capacity in " << path << "\n";
        return false;
    }
    if (numNets <= 0) {
        cerr << "[ERROR] Invalid num_of_nets in " << path << "\n";
        return false;
    }
    return true;
}

// Parse "E_00_10" → suffix "00_10"
static bool parseEdgeVarSuffix(const string &tok, string &suffix) {
    if (tok.size() < 7) return false;
    if (tok[0] != 'E' || tok[1] != '_') return false;
    size_t first = tok.find('_');
    size_t second = tok.find('_', first + 1);
    if (first == string::npos || second == string::npos) return false;

    string s1 = tok.substr(first + 1, second - first - 1);
    string s2 = tok.substr(second + 1);
    if (s1.size() != 2 || s2.size() != 2) return false;
    suffix = s1 + "_" + s2;
    return true;
}

// Scan library/<testcase>/net<netId>/
// Collect patterns, sort by wirelength, keep topN
static void loadPatternsForNet(const string &testcaseName,
                               int netId,
                               int topN,
                               const vector<Edge> &edges,
                               const map<string,int> &edgeIndex,
                               vector<Pattern> &outPatterns)
{
    outPatterns.clear();

    string dirPath = "library/" + testcaseName + "/net" + to_string(netId);
    DIR *dp = opendir(dirPath.c_str());
    if (!dp) {
        cerr << "[WARN] Cannot open " << dirPath << " (no patterns for net "
             << netId << ")\n";
        return;
    }

    struct Cand {
        string filename;
        int wire;
    };
    vector<Cand> candidates;

    while (true) {
        dirent *de = readdir(dp);
        if (!de) break;
        string name = de->d_name;
        if (name == "." || name == "..") continue;
        if (name.rfind("len", 0) != 0) continue; // must start with "len"

        size_t us = name.find('_', 3); // len<wire>_k.txt
        size_t dot = name.rfind(".txt");
        if (dot == string::npos) continue;
        if (us == string::npos || us > dot) continue;

        string wireStr = name.substr(3, us - 3);
        int wire = atoi(wireStr.c_str());
        if (wire <= 0) continue;

        Cand c;
        c.filename = dirPath + "/" + name;
        c.wire = wire;
        candidates.push_back(c);
    }
    closedir(dp);

    if (candidates.empty()) {
        cerr << "[WARN] No len*.txt patterns in " << dirPath << " for net "
             << netId << "\n";
        return;
    }

    // Sort by (wire, filename) and keep topN
    sort(candidates.begin(), candidates.end(),
         [](const Cand &a, const Cand &b) {
             if (a.wire != b.wire) return a.wire < b.wire;
             return a.filename < b.filename;
         });

    if (topN <= 0) topN = 1;
    if ((int)candidates.size() > topN) {
        candidates.resize(topN);
    }

    // Now actually parse each pattern's edges
    for (size_t i = 0; i < candidates.size(); ++i) {
        const Cand &c = candidates[i];

        ifstream fin(c.filename.c_str());
        if (!fin) {
            cerr << "[WARN] Cannot open pattern file " << c.filename << "\n";
            continue;
        }

        Pattern pat;
        pat.filename = c.filename;
        pat.wire = c.wire;

        string line;
        while (getline(fin, line)) {
            string s = trim(line);
            if (s.empty()) continue;
            if (s[0] == '#') continue;

            istringstream iss(s);
            string tok;
            iss >> tok;
            string suf;
            if (!parseEdgeVarSuffix(tok, suf)) continue;

            auto it = edgeIndex.find(suf);
            if (it == edgeIndex.end()) {
                cerr << "[WARN] Edge " << suf << " in " << c.filename
                     << " not in grid; ignoring\n";
                continue;
            }
            pat.edges.push_back(it->second);
        }
        fin.close();

        // de-duplicate edges just in case
        sort(pat.edges.begin(), pat.edges.end());
        pat.edges.erase(unique(pat.edges.begin(), pat.edges.end()), pat.edges.end());

        if (pat.edges.empty()) {
            cerr << "[WARN] Pattern " << c.filename << " has no edges; skipped\n";
            continue;
        }

        outPatterns.push_back(pat);
    }

    if (outPatterns.empty()) {
        cerr << "[WARN] All patterns for net " << netId
             << " were empty or unreadable\n";
    }
}

int main(int argc, char *argv[]) {
    if (argc < 2 || argc > 3) {
        cerr << "Usage: bin/gen_global_lp <testcase_name> [topN]\n";
        cerr << "Example:\n";
        cerr << "  bin/gen_global_lp sample2_4_5 30\n";
        return 1;
    }

    string testcaseName = argv[1];
    int topN = 10;
    if (argc >= 3) {
        topN = atoi(argv[2]);
        if (topN <= 0) topN = 10;
    }

    int rows, cols, capacity, numNets;
    if (!parseTestcaseHeader(testcaseName, rows, cols, capacity, numNets)) {
        return 1;
    }

    // Build grid edges and index
    vector<Edge> edges;
    map<string,int> edgeIndex;

    // Horizontal edges: (x,y)-(x+1,y)
    for (int y = 0; y < rows; ++y) {
        for (int x = 0; x < cols - 1; ++x) {
            Edge e;
            e.x1 = x;   e.y1 = y;
            e.x2 = x+1; e.y2 = y;
            e.name = coordCode(x,y) + "_" + coordCode(x+1,y);
            int idx = (int)edges.size();
            edges.push_back(e);
            edgeIndex[e.name] = idx;
        }
    }
    // Vertical edges: (x,y)-(x,y+1)
    for (int x = 0; x < cols; ++x) {
        for (int y = 0; y < rows - 1; ++y) {
            Edge e;
            e.x1 = x;   e.y1 = y;
            e.x2 = x;   e.y2 = y+1;
            e.name = coordCode(x,y) + "_" + coordCode(x,y+1);
            int idx = (int)edges.size();
            edges.push_back(e);
            edgeIndex[e.name] = idx;
        }
    }

    if (edges.empty()) {
        cerr << "[ERROR] No edges in grid\n";
        return 1;
    }

    // Load patterns for each net
    vector< vector<Pattern> > netPatterns(numNets + 1);
    for (int n = 1; n <= numNets; ++n) {
        loadPatternsForNet(testcaseName, n, topN, edges, edgeIndex, netPatterns[n]);
        if (netPatterns[n].empty()) {
            cerr << "[ERROR] Net " << n << " has no patterns; cannot build ILP.\n";
            return 1;
        }
    }

    // For capacity constraints, precompute which (net,pattern) uses each edge
    vector< vector< pair<int,int> > > edgeUsage(edges.size());
    for (int n = 1; n <= numNets; ++n) {
        const auto &pvec = netPatterns[n];
        for (size_t p = 0; p < pvec.size(); ++p) {
            for (int eIdx : pvec[p].edges) {
                if (eIdx < 0 || eIdx >= (int)edges.size()) continue;
                edgeUsage[eIdx].push_back({n, (int)p});
            }
        }
    }

    // Ensure outputLP directory exists
    mkdir("outputLP", 0777);
    string lpPath = "outputLP/" + testcaseName + ".lp";
    ofstream lp(lpPath.c_str());
    if (!lp) {
        cerr << "[ERROR] Cannot open " << lpPath << " for writing\n";
        return 1;
    }

    lp << "\\ Global routing ILP for " << testcaseName << "\n";
    lp << "\\ GridMap " << rows << "x" << cols
       << ", routing_capacity = " << capacity
       << ", nets = " << numNets << "\n\n";

    // Objective
    lp << "Minimize\n  obj: ";
    bool firstTerm = true;
    for (int n = 1; n <= numNets; ++n) {
        const auto &pvec = netPatterns[n];
        for (size_t p = 0; p < pvec.size(); ++p) {
            if (!firstTerm) lp << " + ";
            firstTerm = false;
            int wire = pvec[p].wire;
            lp << wire << " z_n" << n << "_p" << (p+1);
        }
    }
    lp << "\n\nSubject To\n";

    // "choose one pattern" constraints
    for (int n = 1; n <= numNets; ++n) {
        const auto &pvec = netPatterns[n];
        lp << "  net" << n << "_choose_one: ";
        for (size_t p = 0; p < pvec.size(); ++p) {
            if (p > 0) lp << " + ";
            lp << "z_n" << n << "_p" << (p+1);
        }
        lp << " = 1\n";
    }
    lp << "\n";

    // Capacity constraints on each edge
    for (size_t e = 0; e < edges.size(); ++e) {
        const auto &users = edgeUsage[e];
        if (users.empty()) continue; // no pattern ever uses this edge

        lp << "  cap_" << edges[e].name << ": ";
        for (size_t k = 0; k < users.size(); ++k) {
            int n = users[k].first;
            int p = users[k].second;
            if (k > 0) lp << " + ";
            lp << "z_n" << n << "_p" << (p+1);
        }
        lp << " <= " << capacity << "\n";
    }

    // Binary variables
    lp << "\nBinary\n";
    for (int n = 1; n <= numNets; ++n) {
        const auto &pvec = netPatterns[n];
        for (size_t p = 0; p < pvec.size(); ++p) {
            lp << "  z_n" << n << "_p" << (p+1) << "\n";
        }
    }
    lp << "\nEnd\n";

    lp.close();
    cout << "[INFO] Wrote global LP to " << lpPath
         << " with top " << topN << " patterns per net (or fewer if not available)\n";
    return 0;
}
