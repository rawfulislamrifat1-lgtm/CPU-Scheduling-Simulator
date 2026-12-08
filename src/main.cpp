#include <iostream>
#include <vector>
#include <algorithm>
#include <iomanip>
#include <queue>
#include <string>

using namespace std;

struct Process {
    int pid;
    int arrival;
    int burst;
    int priority;
    int remaining;
    int completion;
    int turnaround;
    int waiting;
};

struct GanttBlock {
    int pid;
    int start;
    int end;
};

void clearInputStream() {
    cin.clear();
    cin.ignore(10000, '\n');
}

void printResults(vector<Process> procs, const vector<GanttBlock>& gantt, const string& title) {
    sort(procs.begin(), procs.end(), [](const Process& a, const Process& b) {
        return a.pid < b.pid;
    });

    cout << "\n============================================================\n";
    cout << "  " << title << "\n";
    cout << "============================================================\n\n";

    cout << "Gantt Chart:\n ";
    for (const auto& b : gantt) {
        cout << "+-------";
    }
    cout << "+\n ";

    for (const auto& b : gantt) {
        if (b.pid == -1)
            cout << "| IDLE  ";
        else
            cout << "|  P" << left << setw(4) << b.pid;
    }
    cout << "|\n ";

    for (const auto& b : gantt) {
        cout << "+-------";
    }
    cout << "+\n ";

    cout << gantt.front().start;
    for (const auto& b : gantt) {
        cout << setw(8) << right << b.end;
    }
    cout << "\n\n";

    cout << left << setw(8) << "PID"
         << setw(10) << "Arrival"
         << setw(10) << "Burst"
         << setw(10) << "Priority"
         << setw(12) << "Completion"
         << setw(12) << "Turnaround"
         << setw(10) << "Waiting" << "\n";
    cout << string(72, '-') << "\n";

    double totalTAT = 0, totalWT = 0;
    for (const auto& p : procs) {
        totalTAT += p.turnaround;
        totalWT += p.waiting;
        cout << "P" << left << setw(7) << p.pid
             << setw(10) << p.arrival
             << setw(10) << p.burst
             << setw(10) << p.priority
             << setw(12) << p.completion
             << setw(12) << p.turnaround
             << setw(10) << p.waiting << "\n";
    }

    cout << string(72, '-') << "\n";
    cout << fixed << setprecision(2);
    cout << "Average Turnaround Time : " << totalTAT / procs.size() << "\n";
    cout << "Average Waiting Time    : " << totalWT / procs.size() << "\n";
}

void simulateFCFS(vector<Process> procs) {
    sort(procs.begin(), procs.end(), [](const Process& a, const Process& b) {
        if (a.arrival == b.arrival) return a.pid < b.pid;
        return a.arrival < b.arrival;
    });

    vector<GanttBlock> gantt;
    int currentTime = 0;

    for (auto& p : procs) {
        if (currentTime < p.arrival) {
            gantt.push_back({-1, currentTime, p.arrival});
            currentTime = p.arrival;
        }
        int start = currentTime;
        currentTime += p.burst;
        p.completion = currentTime;
        p.turnaround = p.completion - p.arrival;
        p.waiting = p.turnaround - p.burst;
        gantt.push_back({p.pid, start, currentTime});
    }

    printResults(procs, gantt, "First-Come, First-Served (FCFS)");
}

void simulateSJF(vector<Process> procs) {
    int n = procs.size();
    int completed = 0, currentTime = 0;
    vector<bool> done(n, false);
    vector<GanttBlock> gantt;

    while (completed < n) {
        int idx = -1;
        int minBurst = 1e9;

        for (int i = 0; i < n; i++) {
            if (!done[i] && procs[i].arrival <= currentTime) {
                if (procs[i].burst < minBurst || 
                   (procs[i].burst == minBurst && procs[i].arrival < procs[idx].arrival)) {
                    minBurst = procs[i].burst;
                    idx = i;
                }
            }
        }

        if (idx == -1) {
            int nextArrival = 1e9;
            for (int i = 0; i < n; i++) {
                if (!done[i]) nextArrival = min(nextArrival, procs[i].arrival);
            }
            gantt.push_back({-1, currentTime, nextArrival});
            currentTime = nextArrival;
        } else {
            int start = currentTime;
            currentTime += procs[idx].burst;
            procs[idx].completion = currentTime;
            procs[idx].turnaround = procs[idx].completion - procs[idx].arrival;
            procs[idx].waiting = procs[idx].turnaround - procs[idx].burst;
            done[idx] = true;
            completed++;
            gantt.push_back({procs[idx].pid, start, currentTime});
        }
    }

    printResults(procs, gantt, "Shortest Job First (SJF - Non-Preemptive)");
}

void simulateSRTF(vector<Process> procs) {
    int n = procs.size();
    for (auto& p : procs) p.remaining = p.burst;

    int completed = 0, currentTime = 0;
    vector<GanttBlock> gantt;

    while (completed < n) {
        int idx = -1;
        int minRemaining = 1e9;

        for (int i = 0; i < n; i++) {
            if (procs[i].remaining > 0 && procs[i].arrival <= currentTime) {
                if (procs[i].remaining < minRemaining || 
                   (procs[i].remaining == minRemaining && procs[i].arrival < procs[idx].arrival) ||
                   (procs[i].remaining == minRemaining && procs[i].arrival == procs[idx].arrival && procs[i].pid < procs[idx].pid)) {
                    minRemaining = procs[i].remaining;
                    idx = i;
                }
            }
        }

        if (idx == -1) {
            int nextArrival = 1e9;
            for (int i = 0; i < n; i++) {
                if (procs[i].remaining > 0) nextArrival = min(nextArrival, procs[i].arrival);
            }
            if (!gantt.empty() && gantt.back().pid == -1) {
                gantt.back().end = nextArrival;
            } else {
                gantt.push_back({-1, currentTime, nextArrival});
            }
            currentTime = nextArrival;
        } else {
            if (!gantt.empty() && gantt.back().pid == procs[idx].pid) {
                gantt.back().end = currentTime + 1;
            } else {
                gantt.push_back({procs[idx].pid, currentTime, currentTime + 1});
            }

            procs[idx].remaining--;
            currentTime++;

            if (procs[idx].remaining == 0) {
                procs[idx].completion = currentTime;
                procs[idx].turnaround = procs[idx].completion - procs[idx].arrival;
                procs[idx].waiting = procs[idx].turnaround - procs[idx].burst;
                completed++;
            }
        }
    }

    printResults(procs, gantt, "Shortest Remaining Time First (SRTF - Preemptive SJF)");
}

void simulatePriority(vector<Process> procs) {
    int n = procs.size();
    int completed = 0, currentTime = 0;
    vector<bool> done(n, false);
    vector<GanttBlock> gantt;

    while (completed < n) {
        int idx = -1;
        int highestPrio = 1e9;

        for (int i = 0; i < n; i++) {
            if (!done[i] && procs[i].arrival <= currentTime) {
                if (procs[i].priority < highestPrio || 
                   (procs[i].priority == highestPrio && procs[i].arrival < procs[idx].arrival)) {
                    highestPrio = procs[i].priority;
                    idx = i;
                }
            }
        }

        if (idx == -1) {
            int nextArrival = 1e9;
            for (int i = 0; i < n; i++) {
                if (!done[i]) nextArrival = min(nextArrival, procs[i].arrival);
            }
            gantt.push_back({-1, currentTime, nextArrival});
            currentTime = nextArrival;
        } else {
            int start = currentTime;
            currentTime += procs[idx].burst;
            procs[idx].completion = currentTime;
            procs[idx].turnaround = procs[idx].completion - procs[idx].arrival;
            procs[idx].waiting = procs[idx].turnaround - procs[idx].burst;
            done[idx] = true;
            completed++;
            gantt.push_back({procs[idx].pid, start, currentTime});
        }
    }

    printResults(procs, gantt, "Priority Scheduling (Lower Number = Higher Priority)");
}

void simulateRoundRobin(vector<Process> procs, int quantum) {
    int n = procs.size();
    sort(procs.begin(), procs.end(), [](const Process& a, const Process& b) {
        if (a.arrival == b.arrival) return a.pid < b.pid;
        return a.arrival < b.arrival;
    });

    for (auto& p : procs) p.remaining = p.burst;

    queue<int> q;
    vector<bool> inQueue(n, false);
    vector<GanttBlock> gantt;

    int currentTime = 0, completed = 0, nextIdx = 0;

    while (completed < n) {
        while (nextIdx < n && procs[nextIdx].arrival <= currentTime) {
            if (!inQueue[nextIdx]) {
                q.push(nextIdx);
                inQueue[nextIdx] = true;
            }
            nextIdx++;
        }

        if (q.empty() && nextIdx < n) {
            int nextArrival = procs[nextIdx].arrival;
            gantt.push_back({-1, currentTime, nextArrival});
            currentTime = nextArrival;
            continue;
        }

        int idx = q.front();
        q.pop();

        int start = currentTime;
        int execTime = min(quantum, procs[idx].remaining);
        currentTime += execTime;
        procs[idx].remaining -= execTime;
        gantt.push_back({procs[idx].pid, start, currentTime});

        while (nextIdx < n && procs[nextIdx].arrival <= currentTime) {
            if (!inQueue[nextIdx]) {
                q.push(nextIdx);
                inQueue[nextIdx] = true;
            }
            nextIdx++;
        }

        if (procs[idx].remaining > 0) {
            q.push(idx);
        } else {
            procs[idx].completion = currentTime;
            procs[idx].turnaround = procs[idx].completion - procs[idx].arrival;
            procs[idx].waiting = procs[idx].turnaround - procs[idx].burst;
            completed++;
        }
    }

    printResults(procs, gantt, "Round Robin (Time Quantum = " + to_string(quantum) + ")");
}

vector<Process> loadSampleProcesses() {
    return {
        {1, 0, 5, 2, 5, 0, 0, 0},
        {2, 1, 3, 1, 3, 0, 0, 0},
        {3, 2, 8, 4, 8, 0, 0, 0},
        {4, 3, 6, 3, 6, 0, 0, 0}
    };
}

int main() {
    vector<Process> processes = loadSampleProcesses();
    int choice;

    while (true) {
        cout << "\n=== CPU Scheduling Simulator ===\n";
        cout << "Current Processes Loaded: " << processes.size() << "\n";
        cout << "1. Enter Custom Processes\n";
        cout << "2. Load Default Sample Processes\n";
        cout << "3. Run FCFS\n";
        cout << "4. Run SJF (Non-Preemptive)\n";
        cout << "5. Run SRTF (Preemptive SJF)\n";
        cout << "6. Run Priority (Non-Preemptive)\n";
        cout << "7. Run Round Robin\n";
        cout << "8. Run All Algorithms (Compare)\n";
        cout << "0. Exit\n";
        cout << "Select option: ";

        if (!(cin >> choice)) {
            clearInputStream();
            cout << "Invalid input. Please enter a number from the menu.\n";
            continue;
        }

        if (choice == 0) break;

        if (choice == 1) {
            int n;
            cout << "Enter number of processes: ";
            if (!(cin >> n) || n <= 0) {
                clearInputStream();
                cout << "Invalid count. Number of processes must be at least 1.\n";
                continue;
            }

            vector<Process> customProcs;
            bool valid = true;
            for (int i = 0; i < n; i++) {
                Process p;
                p.pid = i + 1;
                cout << "Process P" << p.pid << " (Arrival Burst Priority): ";
                if (!(cin >> p.arrival >> p.burst >> p.priority) || p.arrival < 0 || p.burst <= 0) {
                    clearInputStream();
                    cout << "Invalid values. Arrival must be >= 0 and Burst must be > 0.\n";
                    valid = false;
                    break;
                }
                p.remaining = p.burst;
                customProcs.push_back(p);
            }
            if (valid) {
                processes = customProcs;
                cout << "Loaded " << processes.size() << " custom processes.\n";
            }
        } else if (choice == 2) {
            processes = loadSampleProcesses();
            cout << "Sample processes loaded.\n";
        } else if (choice == 3) {
            simulateFCFS(processes);
        } else if (choice == 4) {
            simulateSJF(processes);
        } else if (choice == 5) {
            simulateSRTF(processes);
        } else if (choice == 6) {
            simulatePriority(processes);
        } else if (choice == 7) {
            int q;
            cout << "Enter Time Quantum: ";
            if (!(cin >> q) || q <= 0) {
                clearInputStream();
                cout << "Invalid time quantum. Must be greater than 0.\n";
            } else {
                simulateRoundRobin(processes, q);
            }
        } else if (choice == 8) {
            int q;
            cout << "Enter Time Quantum for Round Robin: ";
            if (!(cin >> q) || q <= 0) {
                clearInputStream();
                cout << "Invalid time quantum. Must be greater than 0.\n";
            } else {
                simulateFCFS(processes);
                simulateSJF(processes);
                simulateSRTF(processes);
                simulatePriority(processes);
                simulateRoundRobin(processes, q);
            }
        } else {
            cout << "Unknown option. Select between 0 and 8.\n";
        }
    }

    return 0;
}