#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <iomanip>
#include <algorithm>
#include <unistd.h>
#include <sys/sysinfo.h>
#include <dirent.h>
#include <signal.h>
#include <termios.h>
#include <fcntl.h>

using namespace std;

struct Process {
    int pid;
    string name;
    double cpuUsage;
    long memoryKB;
    string state;
};

class SystemMonitor {
private:
    struct CPUStats {
        long user, nice, system, idle, iowait, irq, softirq;
    };
    
    CPUStats prevCPU;
    vector<Process> processes;
    string sortBy = "cpu"; // "cpu" or "mem"
    
    CPUStats readCPUStats() {
        CPUStats stats = {0};
        ifstream file("/proc/stat");
        string line;
        
        if (getline(file, line)) {
            istringstream ss(line);
            string cpu;
            ss >> cpu >> stats.user >> stats.nice >> stats.system >> stats.idle 
               >> stats.iowait >> stats.irq >> stats.softirq;
        }
        
        return stats;
    }
    
    double calculateCPUUsage() {
        CPUStats curr = readCPUStats();
        
        long prevTotal = prevCPU.user + prevCPU.nice + prevCPU.system + 
                        prevCPU.idle + prevCPU.iowait + prevCPU.irq + prevCPU.softirq;
        long currTotal = curr.user + curr.nice + curr.system + 
                        curr.idle + curr.iowait + curr.irq + curr.softirq;
        
        long totalDiff = currTotal - prevTotal;
        long idleDiff = curr.idle - prevCPU.idle;
        
        prevCPU = curr;
        
        if (totalDiff == 0) return 0.0;
        return 100.0 * (1.0 - (double)idleDiff / totalDiff);
    }
    
    string readProcessName(int pid) {
        ifstream file("/proc/" + to_string(pid) + "/comm");
        string name;
        getline(file, name);
        return name.empty() ? "unknown" : name;
    }
    
    long readProcessMemory(int pid) {
        ifstream file("/proc/" + to_string(pid) + "/status");
        string line;
        
        while (getline(file, line)) {
            if (line.substr(0, 6) == "VmRSS:") {
                istringstream ss(line);
                string label;
                long memory;
                ss >> label >> memory;
                return memory;
            }
        }
        return 0;
    }
    
    double readProcessCPU(int pid) {
        ifstream file("/proc/" + to_string(pid) + "/stat");
        string line;
        getline(file, line);
        
        istringstream ss(line);
        string temp;
        long utime, stime;
        
        for (int i = 0; i < 13; i++) ss >> temp;
        ss >> utime >> stime;
        
        return (utime + stime) / 100.0;
    }
    
    void readProcesses() {
        processes.clear();
        DIR* dir = opendir("/proc");
        
        if (!dir) return;
        
        struct dirent* entry;
        while ((entry = readdir(dir)) != nullptr) {
            if (entry->d_type == DT_DIR) {
                string name = entry->d_name;
                if (all_of(name.begin(), name.end(), ::isdigit)) {
                    int pid = stoi(name);
                    
                    Process proc;
                    proc.pid = pid;
                    proc.name = readProcessName(pid);
                    proc.memoryKB = readProcessMemory(pid);
                    proc.cpuUsage = readProcessCPU(pid);
                    
                    processes.push_back(proc);
                }
            }
        }
        closedir(dir);
        
        // Sort processes
        if (sortBy == "cpu") {
            sort(processes.begin(), processes.end(), 
                [](const Process& a, const Process& b) {
                    return a.cpuUsage > b.cpuUsage;
                });
        } else {
            sort(processes.begin(), processes.end(), 
                [](const Process& a, const Process& b) {
                    return a.memoryKB > b.memoryKB;
                });
        }
    }
    
public:
    SystemMonitor() {
        prevCPU = readCPUStats();
        sleep(1);
    }
    
    void setSortBy(string sort) {
        sortBy = sort;
    }
    
    bool killProcess(int pid) {
        return kill(pid, SIGTERM) == 0;
    }
    
    void displaySystemInfo() {
        struct sysinfo si;
        sysinfo(&si);
        
        // Clear screen
        cout << "\033[2J\033[H";
        
        cout << "========================================================================" << endl;
        cout << "                    SYSTEM MONITOR TOOL v5.0                           " << endl;
        cout << "========================================================================" << endl;
        
        // CPU Usage
        double cpuUsage = calculateCPUUsage();
        cout << "CPU Usage: " << fixed << setprecision(2) << setw(6) << cpuUsage << "% [";
        int bars = (int)(cpuUsage / 2.5);
        for (int i = 0; i < 40; i++) {
            cout << (i < bars ? "█" : "░");
        }
        cout << "]" << endl;
        
        // Memory Information
        long totalMem = si.totalram / (1024 * 1024);
        long freeMem = si.freeram / (1024 * 1024);
        long usedMem = totalMem - freeMem;
        double memPercent = (double)usedMem / totalMem * 100;
        
        cout << "Memory:    " << setw(6) << usedMem << "/" << totalMem << " MB (" 
             << fixed << setprecision(1) << setw(5) << memPercent << "%) [";
        bars = (int)(memPercent / 2.5);
        for (int i = 0; i < 40; i++) {
            cout << (i < bars ? "█" : "░");
        }
        cout << "]" << endl;
        
        cout << "========================================================================" << endl;
        cout << "Sort: [" << (sortBy == "cpu" ? "CPU" : "MEM") << "]  |  ";
        cout << "Commands: (c)pu (m)emory (k)ill (q)uit" << endl;
        cout << "========================================================================" << endl;
        
        // Process list header
        cout << left << setw(8) << "PID" << setw(25) << "NAME" 
             << setw(12) << "CPU%" << setw(15) << "MEMORY(MB)" << endl;
        cout << "------------------------------------------------------------------------" << endl;
        
        // Read and display processes
        readProcesses();
        
        int count = 0;
        for (const auto& proc : processes) {
            if (count++ >= 20) break;
            
            cout << left << setw(8) << proc.pid 
                 << setw(25) << proc.name.substr(0, 24)
                 << setw(12) << fixed << setprecision(2) << proc.cpuUsage
                 << setw(15) << (proc.memoryKB / 1024.0) << endl;
        }
        
        cout << "========================================================================" << endl;
        cout << "Total Processes: " << processes.size() << " | Uptime: ";
        
        long uptime = si.uptime;
        int days = uptime / 86400;
        int hours = (uptime % 86400) / 3600;
        int mins = (uptime % 3600) / 60;
        cout << days << "d " << hours << "h " << mins << "m" << endl;
    }
};

// Non-blocking keyboard input
char getKeyPress() {
    struct termios oldt, newt;
    char ch = 0;
    
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    
    int oldf = fcntl(STDIN_FILENO, F_GETFL, 0);
    fcntl(STDIN_FILENO, F_SETFL, oldf | O_NONBLOCK);
    
    ch = getchar();
    
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    fcntl(STDIN_FILENO, F_SETFL, oldf);
    
    return ch;
}

int main() {
    SystemMonitor monitor;
    
    cout << "Starting System Monitor Tool..." << endl;
    cout << "Initializing..." << endl;
    sleep(1);
    
    bool running = true;
    
    while (running) {
        monitor.displaySystemInfo();
        
        // Check for 2 seconds with keyboard input
        for (int i = 0; i < 20 && running; i++) {
            usleep(100000); // 0.1 second
            
            char key = getKeyPress();
            
            switch(key) {
                case 'c':
                case 'C':
                    monitor.setSortBy("cpu");
                    break;
                    
                case 'm':
                case 'M':
                    monitor.setSortBy("mem");
                    break;
                    
                case 'k':
                case 'K':
                    cout << "\nEnter PID to kill: ";
                    int pid;
                    cin >> pid;
                    if (monitor.killProcess(pid)) {
                        cout << "Process " << pid << " terminated successfully." << endl;
                    } else {
                        cout << "Failed to terminate process " << pid << endl;
                    }
                    sleep(2);
                    break;
                    
                case 'q':
                case 'Q':
                    running = false;
                    break;
            }
        }
    }
    
    cout << "\nSystem Monitor terminated." << endl;
    
    return 0;
}