#include <iostream>
#include <vector>
#include <string>
#include <map>
#include <set>
#include <queue>
#include <sstream>
#include <fstream>
#include <algorithm>
#include <cstdlib>
using namespace std;


// Represents an I/O device (block or character type)
struct Resource {
    string name;
    string type; // "block" or "char"
};


struct Manager {

    map<string, Resource>        resources;  
    map<string, string>          owner;      
    map<string, vector<string>>  graph;      // adjacency list for RAG
    map<string, queue<string>>   waitQ;      //  FIFO waiting queue
    set<string>                  processes;  //  process names
    vector<string>               eventLog;   //  event log

    Manager() {
        srand(1); // fixed seed for reproducible random arc selection
    }

    
    // Returns true if a directed arc from to exists
    bool hasArc(const string& from, const string& to) {
        if (!graph.count(from)) return false;
        for (const string& x : graph[from])
            if (x == to) return true;
        return false;
    }

    // Adds a directed arc from to 
    void addArc(const string& from, const string& to) {
        if (!hasArc(from, to))
            graph[from].push_back(to);
    }

    // Removes the directed arc from to
    void removeArc(const string& from, const string& to) {
        if (!graph.count(from)) return;
        vector<string> kept;
        for (const string& x : graph[from])
            if (x != to) kept.push_back(x);
        graph[from] = kept;
    }

    // Ensures a node entry exists in the graph
    void ensureNode(const string& name) {
        if (!graph.count(name)) graph[name] = {};
    }


    void registerProcess(const string& p) {
        processes.insert(p);
        ensureNode(p);
    }

    void registerResource(const string& name, const string& type) {
        resources[name] = {name, type};
        ensureNode(name);
    }


    // Deadlock detection

    bool dfs(const string& current,
             vector<string>& visited,
             vector<pair<string,string>>& usedArcs,
             vector<string>& cycle)
    {
        // Step 3: add current node to L
        // Check if it already appears in L (cycle detected)
        for (int i = 0; i < (int)visited.size(); i++) {
            if (visited[i] == current) {
                // Collect the cycle: from first occurrence of current to end of L
                for (int j = i; j < (int)visited.size(); j++)
                    cycle.push_back(visited[j]);
                cycle.push_back(current); // close the loop
                return true;
            }
        }

        visited.push_back(current);

        // repeatedly pick an unmarked outgoing arc
        while (true) {
            // Collect all unmarked outgoing arcs from current
            vector<string> candidates;
            for (const string& neighbor : graph[current]) {
                bool alreadyMarked = false;
                for (const auto& arc : usedArcs) {
                    if (arc.first == current && arc.second == neighbor) {
                        alreadyMarked = true;
                        break;
                    }
                }
                if (!alreadyMarked) candidates.push_back(neighbor);
            }

            if (candidates.empty()) break;

            //pick one unmarked arc at random and mark it
            int pick = rand() % candidates.size();
            string next = candidates[pick];
            usedArcs.push_back({current, next});

            // Follow the arc and recurse (DFS)
            if (dfs(next, visited, usedArcs, cycle))
                return true;
        }

        // dead end — remove current from L and backtrack
        visited.pop_back();
        return false;
    }

    /*
     *   for each node N in the graph, restart the DFS with N as the starting node.
     *   returns true and fills `cycle` if a cycle is found.
     */
    bool detectDeadlock(vector<string>& cycle) {
        // build a list of all nodes (processes + resources)
        vector<string> allNodes;
        for (const string& p : processes)       allNodes.push_back(p);
        for (const auto&  r : resources)        allNodes.push_back(r.first);

        //try each node as a starting point
        for (const string& startNode : allNodes) {
            vector<string>              visited;  
            vector<pair<string,string>> usedArcs;  
            vector<string>              temp;

            if (dfs(startNode, visited, usedArcs, temp)) {
                cycle = temp;
                return true;
            }
        }
        return false;
    }


    // Allocation logic


    /*
     * After a resource is released, check the waiting queue and
     * give it to the next eligible process if one exists.
     */
    void tryAllocateFromQueue(const string& r) {
        if (owner[r] != "") return; // still held

        while (!waitQ[r].empty()) {
            string next = waitQ[r].front();
            waitQ[r].pop();

            // Skip if this process is no longer waiting in the graph
            if (!hasArc(next, r)) continue;

            // Grant the resource
            removeArc(next, r);
            addArc(r, next);
            owner[r] = next;

            string msg = "resource " + r + " allocated to " + next + " from waiting queue";
            eventLog.push_back(msg);
            cout << "  Allocated " << r << " to " << next << " (from queue)\n";
            break;
        }
    }

    // Core operations
    /*
     * REQUEST p r — process p requests resource r
     * If r is free  → allocate immediately (add arc r→p).
     * If r is held  → block p (add arc p→r), enqueue p, check for deadlock.
     */
    void request(const string& p, const string& r) {
        registerProcess(p);

        if (!resources.count(r)) {
            cout << "  ERROR: unknown resource '" << r << "'\n";
            return;
        }

        // Process already owns this resource
        if (owner[r] == p) {
            cout << "  " << p << " already holds " << r << "\n";
            return;
        }

        if (owner[r] == "") {
            // Resource is free — grant immediately
            owner[r] = p;
            addArc(r, p);
            cout << "  " << p << " acquired " << r << "\n";
            eventLog.push_back(p + " acquired " + r);
        } else {
            // Resource is held by another process — block p
            addArc(p, r);
            waitQ[r].push(p);
            cout << "  " << p << " is blocked waiting for " << r
                 << " (held by " << owner[r] << ")\n";
            eventLog.push_back(p + " blocked waiting for " + r);

            // Run deadlock detection after every blocked request (per spec)
            vector<string> cycle;
            if (detectDeadlock(cycle)) {
                cout << "  *** DEADLOCK DETECTED: ";
                for (int i = 0; i < (int)cycle.size(); i++) {
                    cout << cycle[i];
                    if (i + 1 < (int)cycle.size()) cout << " -> ";
                }
                cout << " ***\n";
            } else {
                cout << "  No deadlock detected\n";
            }
        }
    }

    /*
     * releases and removes the arc r→p, frees the resource, and tries to
     * allocate it to the next waiting process.
     */
    void release(const string& p, const string& r) {
        if (!resources.count(r)) {
            cout << "  ERROR: unknown resource '" << r << "'\n";
            return;
        }
        if (owner[r] != p) {
            cout << "  ERROR: " << p << " does not hold " << r << "\n";
            return;
        }

        removeArc(r, p);
        owner[r] = "";
        cout << "  " << p << " released " << r << "\n";
        eventLog.push_back(p + " released " + r);

        tryAllocateFromQueue(r);
    }


    void showGraph() {
        cout << "\n--- Resource Allocation Graph ---\n";
        bool anyArc = false;
        for (const auto& entry : graph) {
            for (const string& to : entry.second) {
                string label = resources.count(entry.first) ? "[R->P held]"
                             : resources.count(to)          ? "[P->R wait]"
                             :                                "";
                cout << "  " << entry.first << " -> " << to << "  " << label << "\n";
                anyArc = true;
            }
        }
        if (!anyArc) cout << "  (no arcs)\n";
        cout << "---------------------------------\n";
    }

    void report() {
        cout << "\n========== FINAL REPORT ==========\n";
        cout << "Processes : " << processes.size() << "\n";
        cout << "Resources : " << resources.size() << "\n";
 
        cout << "\nEvent log:\n";
        for (const string& e : eventLog)
            cout << "  [+] " << e << "\n";
 
        vector<string> cycle;
        cout << "\nFinal system state: ";
        if (detectDeadlock(cycle)) {
            cout << "DEADLOCK\n  Cycle: ";
            for (int i = 0; i < (int)cycle.size(); i++) {
                cout << cycle[i];
                if (i + 1 < (int)cycle.size()) cout << " -> ";
            }
            cout << "\n";
        } else {
            cout << "NO DEADLOCK\n";
        }
        cout << "===================================\n";
    }


    // Command interpreter
  

   /*
     * Supported commands (one per line):
     *   RESOURCE <name> <type>   — register a resource
     *   REQUEST  <process> <res> — process requests resource
     *   RELEASE  <process> <res> — process releases resource
     *   SHOW                     — print the current RAG
     */
    void run(const vector<string>& lines) {
        for (const string& line : lines) {
            if (line.empty()) continue;
 
            string cmd, a, b;
            stringstream ss(line);
            ss >> cmd >> a >> b;
 
            cout << "\n[CMD] " << line << "\n";
 
            if (cmd == "RESOURCE") {
                registerResource(a, b);
                cout << "  Registered resource '" << a << "' (type: " << b << ")\n";
            }
            else if (cmd == "REQUEST") {
                request(a, b);
            }
            else if (cmd == "RELEASE") {
                release(a, b);
            }
            else if (cmd == "SHOW") {
                showGraph();
            }
            else {
                cout << "  ERROR: unknown command '" << cmd << "'\n";
            }
        }
 
        report();
    }
};

//main function 

int main(int argc, char* argv[]) {
    vector<string> commands;
    string line;

    if (argc > 1) {
        // Read commands from file if a path is provided
        ifstream in(argv[1]);
        if (!in) {
            cerr << "Cannot open file: " << argv[1] << "\n";
            return 1;
        }
        while (getline(in, line))
            if (!line.empty()) commands.push_back(line);
    } else {
        //   P1 holds printer, waits for scanner
        //   P2 holds scanner, waits for printer  →  deadlock
        commands = {
            "RESOURCE printer char",
            "RESOURCE scanner char",
            "RESOURCE usb block",
            "RESOURCE bluray block",

            "REQUEST P1 printer",   // P1 gets printer
            "REQUEST P2 scanner",   // P2 gets scanner
            "REQUEST P1 scanner",   // P1 blocks (scanner held by P2)
            "REQUEST P2 printer",   // P2 blocks (printer held by P1) → deadlock
            "SHOW"
        };
    }

    Manager mgr;
    mgr.run(commands);
    return 0;
}
