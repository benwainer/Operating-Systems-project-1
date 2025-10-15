# 🧠 Smash Shell

A custom-built Linux shell implemented in C++, simulating the behavior of Bash 🖥️
The project focuses on process management, signal handling, and inter-process communication — all done at the system call level.

🔹 **Core Features**

**Built-in Commands**:
Implements essential shell commands such as cd, pwd, jobs, fg, bg, kill, quit, setcore, getfiletype, and more ⚙️

**External Commands**:
Executes external programs using fork() and execv(), supporting both foreground and background (&) execution.

**Job Control System**:
Manages processes through a jobs list, tracking running, stopped, and finished jobs 📋

**Pipes & Redirection**:
Supports I/O redirection (>, >>) and pipes (|, |&) for command chaining 🔄

**Signal Handling**:
Handles Ctrl+C, Ctrl+Z, and alarms (SIGALRM) for responsive and safe process control 🚦

⚙️ **Technical Highlights**

Built from scratch using low-level system calls (fork, execv, waitpid, setpgrp, kill, chdir)

Implements signal routing and process grouping for full control over child processes

Designed a robust job management structure for tracking background tasks

Includes error handling via perror() with clean, consistent output formatting

Supports an optional timeout feature ⏳ that kills long-running processes automatically

🧠 **Concepts Used**

Processes • Signals • System Calls • Job Control • Inter-Process Communication • Error Handling • Linux API • Low-Level Programming
