#include <iostream>
#include <signal.h>
#include "signals.h"
#include "Commands.h"
#include <vector>

using namespace std;

void ctrlZHandler(int sig_num) {
    cout << "smash: got ctrl-Z" << std::endl;
    SmallShell &shell = SmallShell::getInstance();
    bool found_job = false;
    if (shell.fg_pid != 0)
    {
        for(auto job = shell.jobs_list->jobs_list.begin() ;job != shell.jobs_list->jobs_list.end(); job++)
        {
            if(job->pid == shell.fg_pid)
            {
                found_job = true;
                job->is_stopped = true;
                job->creation_time = time(0);
            }
        }
        if(!found_job){
            shell.jobs_list->addJob(shell.fg_pid, shell.fg_command, true);
        }
        if(kill(shell.fg_pid, SIGSTOP) == -1){
            perror("smash error: kill failed");
            return;
        }
        cout << "smash: process " << shell.fg_pid << " was stopped" << std::endl;
    }
}

void ctrlCHandler(int sig_num) {
    cout << "smash: got ctrl-C" << std::endl;
    SmallShell &shell = SmallShell::getInstance();
    if (shell.fg_pid != 0)
    {
        if(kill(shell.fg_pid, SIGKILL) == -1){
            perror("smash error: kill failed");
            return;
        }
        cout << "smash: process " << shell.fg_pid << " was killed" << std::endl;
    }

}

void alarmHandler(int sig_num) {
    // TODO: Add your implementation
}

