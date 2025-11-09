# System Monitor Tool

A comprehensive system monitoring tool written in C++ that displays real-time information about system processes, CPU usage, and memory consumption, similar to the 'top' command.

## Features

### Day 1: System Data & UI Layout
- Real-time CPU usage monitoring
- Memory usage tracking with visual bars
- System uptime display
- Clean, formatted user interface

### Day 2: Process List
- Display all running processes
- Show PID, process name, CPU%, and memory usage
- Read process information from /proc filesystem

### Day 3: Process Sorting
- Sort processes by CPU usage
- Sort processes by memory usage
- Interactive sorting controls

### Day 4: Kill Process Functionality
- Terminate processes by PID
- Proper error handling and user feedback
- Requires root/sudo permissions

### Day 5: Real-time Updates
- Automatic refresh every 2 seconds
- Non-blocking keyboard input
- Smooth user experience

## Compilation

```bash
g++ -o sysmonitor system_monitor.cpp -lpthread
```

## Usage

Run with sudo for full functionality:

```bash
sudo ./sysmonitor
```

## Keyboard Controls

- **c** - Sort by CPU usage
- **m** - Sort by memory usage
- **k** - Kill a process (enter PID when prompted)
- **q** - Quit the application

## System Requirements

- Linux operating system (uses /proc filesystem)
- GCC compiler with C++11 support
- Root/sudo access for killing processes

## Technical Details

The tool uses:
- `/proc/stat` for CPU statistics
- `/proc/[pid]/` for process information
- `sys/sysinfo.h` for system information
- POSIX signals for process termination
- Termios for non-blocking input

## Project Structure

- `system_monitor.cpp` - Main implementation file
- `README.md` - This documentation
- `Makefile` - Build configuration

## Notes

- CPU usage is calculated by sampling at intervals
- Memory values are in MB
- Only top 20 processes are displayed
- Requires /proc filesystem (Linux only)

## Author

Created as part of LSP Assignment 3
