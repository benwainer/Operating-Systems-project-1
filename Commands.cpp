#include <unistd.h>
#include <string.h>
#include <iostream>
#include <vector>
#include <sstream>
#include <sys/wait.h>
#include <iomanip>
#include "Commands.h"
#include <time.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/types.h>

using namespace std;

const std::string WHITESPACE = " \n\r\t\f\v";

#if 0
#define FUNC_ENTRY()  \
  cout << __PRETTY_FUNCTION__ << " --> " << endl;

#define FUNC_EXIT()  \
  cout << __PRETTY_FUNCTION__ << " <-- " << endl;
#else
#define FUNC_ENTRY()
#define FUNC_EXIT()
#endif

string _ltrim(const std::string& s)
{
    size_t start = s.find_first_not_of(WHITESPACE);
    return (start == std::string::npos) ? "" : s.substr(start);
}

string _rtrim(const std::string& s)
{
    size_t end = s.find_last_not_of(WHITESPACE);
    return (end == std::string::npos) ? "" : s.substr(0, end + 1);
}

string _trim(const std::string& s)
{
    return _rtrim(_ltrim(s));
}

int _parseCommandLine(const char* cmd_line, char** args) {
    FUNC_ENTRY()
    int i = 0;
    std::istringstream iss(_trim(string(cmd_line)).c_str());
    for(std::string s; iss >> s; ) {
        args[i] = (char*)malloc(s.length()+1);
        memset(args[i], 0, s.length()+1);
        strcpy(args[i], s.c_str());
        args[++i] = NULL;
    }
    return i;

    FUNC_EXIT()
}

bool _isBackgroundComamnd(const char* cmd_line) {
    const string str(cmd_line);
    return str[str.find_last_not_of(WHITESPACE)] == '&';
}

void _removeBackgroundSign(char* cmd_line) {
    const string str(cmd_line);
    // find last character other than spaces
    unsigned int idx = str.find_last_not_of(WHITESPACE);
    // if all characters are spaces then return
    if (idx == string::npos) {
        return;
    }
    // if the command line does not end with & then return
    if (cmd_line[idx] != '&') {
        return;
    }
    // replace the & (background sign) with space and then remove all tailing spaces.
    cmd_line[idx] = ' ';
    // truncate the command line string up to the last non-space character
    cmd_line[str.find_last_not_of(WHITESPACE, idx) + 1] = 0;
}

// TODO: Add your implementation for classes in Commands.h

SmallShell::SmallShell() {
// TODO: add your implementation
    strcpy(this->prompt,"smash");
    this->smash_pid = 0;
    //strcpy(this->last_pwd,"");
    this->last_pwd = nullptr;
    this->jobs_list = new JobsList();
    this->fg_command = nullptr;
    this->fg_pid = 0;

}

SmallShell::~SmallShell() {
    delete jobs_list;
// TODO: add your implementation
}
pid_t SmallShell::getShellPid() {
    return getpid();
}
/**
* Creates and returns a pointer to Command class which matches the given command line (cmd_line)
*/
Command * SmallShell::CreateCommand(const char* cmd_line) {
    // For example:

    string cmd_s = _trim(string(cmd_line));
    string firstWord = cmd_s.substr(0, cmd_s.find_first_of(" \n"));

    //char* command_args[COMMAND_MAX_ARGS];

    //bool is_background = false;

    //pipe / redirection
    if(cmd_s.find("|") != std::string::npos) {
        return new PipeCommand(cmd_line);
    }
    else if(cmd_s.find(">") != std::string::npos) {
        return new RedirectionCommand(cmd_line);
    }
//   else if(firstWord.back() == '&'){
//      is_background = true;
//      firstWord.pop_back();
//  }
    if(firstWord.compare("") == 0) {
        return nullptr;
    }

    if (firstWord.compare("pwd") == 0) {
        return new GetCurrDirCommand(cmd_line);
    }
    else if (firstWord.compare("showpid") == 0) {
        return new ShowPidCommand(cmd_line);
    }
    else if (firstWord.compare("chprompt") == 0) {
        return new ChPromptCommand(cmd_line);
    }
    else if (firstWord.compare("cd") == 0) {
        return new ChangeDirCommand(cmd_line);
    }
    else if (firstWord.compare("jobs") == 0) {
        return new JobsCommand(cmd_line/*, &this->jobs_list*/);
    }
    else if (firstWord.compare("fg") == 0) {
        return new ForegroundCommand(cmd_line/*, &this->jobs_list*/);
    }
    else if (firstWord.compare("bg") == 0) {
        return new BackgroundCommand(cmd_line/*, &this->jobs_list*/);
    }
    else if (firstWord.compare("quit") == 0) {
        return new QuitCommand(cmd_line/*, &this->jobs_list*/);
    }
    else if (firstWord.compare("kill") == 0) {
        return new KillCommand(cmd_line/*, &this->jobs_list*/);
    }
    if (firstWord.compare("setcore") == 0) {
        return new SetcoreCommand(cmd_line);
    }
    if (firstWord.compare("getfiletype") == 0) {
        return new GetFileTypeCommand(cmd_line);
    }
    if (firstWord.compare("chmod") == 0) {
        return new ChmodCommand(cmd_line);
    }
    else {
        return new ExternalCommand(cmd_line);
    }

    return nullptr;
}

void SmallShell::executeCommand(const char *cmd_line) {
    // TODO: Add your implementation here
    // for example:
    this->jobs_list->removeFinishedJobs(); //before execute any command need to delete finished jobs
    Command* cmd = CreateCommand(cmd_line);
    if (cmd != nullptr){
        cmd->execute();
    }
    // Command* cmd = CreateCommand(cmd_line);
    // cmd->execute();
    // Please note that you must fork smash process for some commands (e.g., external commands....)
}

void SmallShell::changePrompt(const char* new_prompt){
    strcpy(this->prompt, new_prompt);
}

/*_JobsList_*/
JobsList::JobsList() {
    jobs_list = vector<JobEntry>();
}

JobsList::JobEntry::JobEntry(int job_id, Command *command, bool is_stopped) {
    this->command = command;
    strcpy((this->command->command_line), command->command_line);
    this->job_id = job_id;
    this->pid = -1;
    this->creation_time = time(0);
    this->is_stopped = is_stopped;
}

int JobsList::JobEntry::getTimeDiff() {
    return (int) difftime(time(nullptr),this->creation_time);
}

JobsList::JobEntry* JobsList::getJobById(int JobId){
    this->removeFinishedJobs();
    for (auto job = jobs_list.begin(); job != jobs_list.end();)
    {
        if(job->job_id == JobId){
            return &(*job);
        }
        ++job;
    }
    return nullptr;
}
void JobsList::removeJobById(int JobId){
    for (auto job = jobs_list.begin(); job != jobs_list.end();)
    {
        if(job->job_id == JobId){
            this->jobs_list.erase(job);
            return;
        }
        else{
            ++job;
        }
    }
}
JobsList::JobEntry* JobsList::getLastJob(int* lastJobId){
    if(jobs_list.size() == 0){
        return nullptr;
    }
    else{
        //JobEntry last_job_entry = jobs_list.back();
        if(lastJobId != nullptr){
            *lastJobId = jobs_list.back().job_id;
        }
        return &(jobs_list.back());
    }
}
JobsList::JobEntry* JobsList::getLastStoppedJob(int *jobId){
    JobEntry* max_stopped_ptr = nullptr;
    for (auto job = jobs_list.begin(); job != jobs_list.end();)
    {
        if(job->is_stopped){
            max_stopped_ptr = &(*job);
        }
        ++job;
    }
    if(max_stopped_ptr != nullptr && jobId != nullptr){
        *jobId = max_stopped_ptr->job_id;
    }
    return max_stopped_ptr;
}

//JobsList
void JobsList::addJob(int job_pid, Command* cmd, bool isStopped)
{
    this->removeFinishedJobs();
    int job_id = 0;
    if(this->jobs_list.empty())
    {
        job_id = 1;
    }
    else
    {
        this->getLastJob(&job_id);
        job_id++;
    }
    JobEntry job(job_id,cmd,isStopped);
    job.pid = job_pid;
    this->jobs_list.push_back(job);
}
void JobsList::printJobsList()
{
    for(auto job = this->jobs_list.begin();job != this->jobs_list.end(); job++)
    {
        if(job->is_stopped)//stopped
            cout << "[" << job->job_id << "] " << job->command->command_line <<" : " <<
                 job->pid<<" "<< job->getTimeDiff()<<" secs (stopped)"<<endl;
        else
            cout << "[" << job->job_id << "] " << job->command->command_line <<" : " <<
                 job->pid<<" "<< job->getTimeDiff()<<" secs"<<endl;
    }

}


void JobsList:: killAllJobs()
{
    for(auto job: jobs_list)
    {
        if (kill(job.pid, SIGKILL))
        {
            perror("smash error: kill failed");
            return;
        }
    }
}
void JobsList:: removeFinishedJobs()
{
    if(jobs_list.size() == 0){
        return;
    }
    for(auto job = jobs_list.begin(); job != jobs_list.end();)
    {
        int status = waitpid(job->pid, nullptr, WNOHANG);
        if(status == -1){
            perror("smash error: waitpid failed");
            exit(1);
        }
        if(status)
        {
            jobs_list.erase(job);
        }
        else {
            ++job;
        }

    }
}

void JobsList::printKilledJobs()
{
    for (auto job: jobs_list)
    {
        std::cout << job.pid << ": " << job.command->command_line << std::endl;
    }
}
/*_COMMAND_*/
Command::Command(const char* cmd_line)  {
    strcpy(this->command_line, cmd_line);
}
/*_BUILTIN_*/
BuiltInCommand::BuiltInCommand(const char* cmd_line) : Command(cmd_line)
{
    char temp_cmd_line[COMMAND_LINE_MAX_CHARACTERS] = {0};
    strcpy(temp_cmd_line, cmd_line);
    _removeBackgroundSign(temp_cmd_line);
    strcpy(this->command_line, temp_cmd_line);
}


/*_CHPROMPT__*/
ChPromptCommand::ChPromptCommand(const char* cmd_line) : BuiltInCommand(cmd_line) {}
void ChPromptCommand::execute()
{
    char* command_args[COMMAND_MAX_ARGS];
    int num_of_args = _parseCommandLine(this->command_line, command_args);
    SmallShell& shell = SmallShell::getInstance();
    if(num_of_args == 1){
        shell.changePrompt("smash");
    }
    else {
        shell.changePrompt(command_args[1]);
    }
}
/*_JOBS_*/
JobsCommand::JobsCommand(const char* cmd_line) : BuiltInCommand(cmd_line){}
void JobsCommand::execute()
{
    SmallShell& shell = SmallShell::getInstance();
    JobsList* jobsList = shell.jobs_list;
    jobsList->removeFinishedJobs();
    jobsList->printJobsList();
}

GetCurrDirCommand::GetCurrDirCommand(const char *cmd_line) : BuiltInCommand(cmd_line) {}
void GetCurrDirCommand::execute() {
    char cwd[COMMAND_ARGS_MAX_LENGTH];
    if (getcwd(cwd, sizeof(cwd)) == NULL){
        perror("smash error: getcwd failed");
        return;
    }
    std::cout << cwd << std::endl;
}
ShowPidCommand::ShowPidCommand(const char *cmd_line) : BuiltInCommand(cmd_line) {}
void ShowPidCommand::execute() {
    // Note - getpid() always succeeds and never throws an error, therefore no catch implemented
    SmallShell &shell = SmallShell::getInstance();
    std::cout << "smash pid is " << shell.getShellPid() << std::endl;
}
ChangeDirCommand::ChangeDirCommand(const char* cmd_line/*, char** plastPwd*/) : BuiltInCommand(cmd_line)/*,plast_pwd(plastPwd) */{}
void ChangeDirCommand::execute() {
    SmallShell &shell = SmallShell::getInstance();
    char *old_last_pwd = shell.last_pwd;
    char *command_args[COMMAND_MAX_ARGS];
    int num_of_args = _parseCommandLine(this->command_line, command_args);
    if (num_of_args > 2) {
        std::cerr << "smash error: cd: too many arguments" << std::endl;
        return;
    }
    //char cwd[COMMAND_ARGS_MAX_LENGTH];
    char* cwd;
    if (command_args[1] != nullptr && strcmp(command_args[1], "-") == 0) {
        if (old_last_pwd == nullptr) {
            std::cerr << "smash error: cd: OLDPWD not set" << std::endl;
            return;
        }
        cwd = getcwd(NULL, 0);
        if (cwd == NULL)
        {
            perror("smash error: getcwd failed");
            return;
        }
        if (chdir(old_last_pwd) == -1) {
            perror("smash error: chdir failed");
            return;
        }
    } else {
        cwd = getcwd(NULL, 0);
        if (cwd == NULL)
        {
            perror("smash error: getcwd failed");
            return;
        }
        if (chdir(command_args[1]) == -1) {
            perror("smash error: chdir failed");
            return;
        }
    }
    shell.last_pwd = cwd;
}

/*_Foreground_*/
ForegroundCommand::ForegroundCommand(const char *cmd_line): BuiltInCommand(cmd_line){}
void ForegroundCommand::execute()
{
    SmallShell& shell = SmallShell::getInstance();
    char* command_args[COMMAND_MAX_ARGS];
    int num_of_args = _parseCommandLine(this->command_line, command_args);
    bool is_argument_valid = true;
    int arg_job_id = 0;
    if(command_args[1] != nullptr){
        try{
            arg_job_id = std::stoi(command_args[1]);
            is_argument_valid = true;
        } catch (...) {
            is_argument_valid = false;
        }
    }
    if(num_of_args > 2 || !is_argument_valid){
        std::cerr << "smash error: fg: invalid arguments" << endl;
        return;
    }
    JobsList::JobEntry* job_ptr = nullptr;
    if(num_of_args == 1){
        job_ptr = shell.jobs_list->getLastJob(nullptr);
        if(job_ptr == nullptr){
            std::cerr << "smash error: fg: jobs list is empty" << std::endl;
            return;
        }
    }
    else {
        job_ptr = shell.jobs_list->getJobById(arg_job_id);
        if(job_ptr == nullptr){
            std::cerr << "smash error: fg: job-id " << arg_job_id << " does not exist" << std::endl;
            return;
        }
    }
    std::cout << job_ptr->command->command_line <<" : " << job_ptr->pid << std::endl;
    shell.fg_pid = job_ptr->pid;
    shell.fg_command = job_ptr->command;
    if(kill(job_ptr->pid, SIGCONT) == -1)
    {
        perror("smash error: kill failed");
        return;
    }
    shell.jobs_list->removeFinishedJobs();
    int child_status=0;
    if (waitpid(job_ptr->pid, &child_status, WUNTRACED)==-1)
    {
        perror("smash error: waitpid failed");
        return;
    }
    if(WIFEXITED(child_status) || WIFSIGNALED(child_status)) // if child finished or CtrlC (terminated)
    {
        shell.jobs_list->removeJobById(job_ptr->job_id);// remove job from the jobs list
    }
    shell.fg_pid = 0;
    shell.fg_command = nullptr;
}


/*_Background_*/
BackgroundCommand::BackgroundCommand(const char* cmd_line) : BuiltInCommand(cmd_line){}
void BackgroundCommand::execute()
{
    SmallShell& shell = SmallShell::getInstance();
    shell.jobs_list->removeFinishedJobs();
    char* command_args[COMMAND_MAX_ARGS];
    int num_of_args = _parseCommandLine(this->command_line, command_args);
    bool is_argument_valid = true;
    int arg_job_id = 0;
    if(command_args[1] != nullptr){
        try{
            arg_job_id = std::stoi(command_args[1]);
            is_argument_valid = true;
        } catch (...) {
            is_argument_valid = false;
        }
    }
    if(num_of_args > 2 || !is_argument_valid){
        std::cerr << "smash error: bg: invalid arguments" << endl;
        return;
    }
    JobsList::JobEntry* job_ptr = nullptr;
    if(num_of_args == 1){
        job_ptr = shell.jobs_list->getLastStoppedJob(nullptr);
        if(job_ptr == nullptr)
        {
            std::cerr << "smash error: bg: there is no stopped jobs to resume" << std::endl;
            return;
        }
    }
    else {
        job_ptr = shell.jobs_list->getJobById(arg_job_id);
        if(job_ptr == nullptr){
            std::cerr << "smash error: bg: job-id " << arg_job_id << " does not exist" << std::endl;
            return;
        }
        if(!(job_ptr->is_stopped)){
            std::cerr << "smash error: bg: job-id " << arg_job_id << " is already running in the background" << std::endl;
            return;
        }
    }
    arg_job_id = job_ptr->job_id;
    std::cout << job_ptr->command->command_line <<" : " << job_ptr->pid << endl;
    if(kill(job_ptr->pid, SIGCONT) == -1)
    {
        perror("smash error: kill failed");
        return;
    }
    job_ptr->creation_time = time(0);
    job_ptr->is_stopped = false;
}

/*_QuitCommand_*/
QuitCommand::QuitCommand(const char *cmd_line): BuiltInCommand(cmd_line) {}
void QuitCommand::execute()
{
    SmallShell& shell = SmallShell::getInstance();
    char* command_args[COMMAND_MAX_ARGS];
    _parseCommandLine(this->command_line, command_args);
    if (command_args[1] != nullptr && strcmp(command_args[1], "kill") == 0) {
        shell.jobs_list->removeFinishedJobs();
        std::cout << "smash: sending SIGKILL signal to " << shell.jobs_list->jobs_list.size() << " jobs:" << std::endl;
        shell.jobs_list->printKilledJobs();
        shell.jobs_list->killAllJobs();
    }

    exit(0);
}

/*_KillCommand_*/
KillCommand::KillCommand(const char* cmd_line) : BuiltInCommand(cmd_line) {}
void KillCommand::execute()
{
    SmallShell& shell = SmallShell::getInstance();
    char* command_args[COMMAND_MAX_ARGS];
    int num_of_args = _parseCommandLine(this->command_line, command_args);
    if(num_of_args != 3){
        std::cerr << "smash error: kill: invalid arguments" << endl;
        return;
    }
    bool is_argument_valid = true;
    int arg_job_id = 0;
    int arg_sig_num = 0;
    JobsList::JobEntry* job_ptr = nullptr;
    if(command_args[1] != nullptr && command_args[2] != nullptr){
        try{
            arg_job_id = std::stoi(command_args[2]);
            arg_sig_num = (-1) * std::stoi(command_args[1]);
            is_argument_valid = true;
        } catch (...) {
            is_argument_valid = false;
        }
    }
    if(!is_argument_valid || arg_sig_num < 0){
        std::cerr << "smash error: kill: invalid arguments" << endl;
        return;
    }
    else {
        job_ptr = shell.jobs_list->getJobById(arg_job_id);
        if (job_ptr == nullptr) {
            std::cerr << "smash error: kill: job-id " << arg_job_id << " does not exist" << std::endl;
            return;
        }
    }

    if (kill(job_ptr->pid, arg_sig_num) == -1 )
    {
        perror("smash error: kill failed");
        return;
    }

    std::cout << "signal number " << arg_sig_num << " was sent to pid " <<  job_ptr->pid << std::endl;

}


/*___External Commands___*/
bool isExternalComplex(const char* command_line) {
    for(int i = 0; i <= (signed)strlen(command_line); i++)
    for(int i = 0; i <= (signed)strlen(command_line); i++)
    {
        if(command_line[i] == '*' || command_line[i] == '?')
            return true;
    }
    return false;
}


ExternalCommand::ExternalCommand(const char* cmd_line) : Command(cmd_line) {}
void ExternalCommand::execute()
{
    SmallShell &shell = SmallShell::getInstance();
    bool is_background_command = _isBackgroundComamnd(this->command_line);
    char new_command_line[strlen(this->command_line)];
    strcpy(new_command_line,this->command_line);
    _removeBackgroundSign(new_command_line);

    char* command_args[COMMAND_MAX_ARGS];
    _parseCommandLine(new_command_line, command_args);
    pid_t pid = fork();
    if (pid == -1) {
        perror("smash error: fork failed");
        return;
    }
    if (pid == 0) //child
    {
        if(setpgrp() == -1)
        {
            perror("smash error: setpgrp failed");
            exit(1);
        }
        if(isExternalComplex(new_command_line)){
            if (execl("/bin/bash", "bash", "-c", new_command_line, nullptr) == -1) {
                perror("smash error: execl failed");
                exit(1);
            }
        }
        else{
            if(execvp(command_args[0], command_args) == -1)
            {
                perror("smash error: execvp failed");
                exit(1);
            }
        }
        //exit(0);

    } else { //father
        shell.fg_pid = pid;
        shell.fg_command = this;
        if(is_background_command){
            shell.jobs_list->addJob(pid, this, false);
            //JobsList::JobEntry *job = shell.jobs_list->getLastJob(nullptr);
            //job->pid = pid;
        }
        else{
//            shell.fg_pid = pid;
//            shell.fg_command = this;
            if(waitpid(pid, nullptr, WUNTRACED)==-1)
            {
                perror("smash error: waitpid failed");
                return;
            }
        }
        shell.fg_pid = 0;
        shell.fg_command = nullptr;
    }
}



/*___Special Commands___*/
/*_PipeCommand_*/
PipeCommand::PipeCommand(const char *cmd_line) : Command(cmd_line) {}
void PipeCommand::execute() {
    SmallShell &shell = SmallShell::getInstance();
    std::string cmd_line_str = std::string(this->command_line);
    bool redirection_to_stderr = false;
    auto pipe_pos = cmd_line_str.find('|');
    if (cmd_line_str.at(pipe_pos + 1) == '&') {
        redirection_to_stderr = true;
    }
    std::string command1 = _trim(cmd_line_str.substr(0, pipe_pos));
    std::string command2;
    if (redirection_to_stderr) {
        command2 = _trim(cmd_line_str.substr(pipe_pos + 2));
    } else {
        command2 = _trim(cmd_line_str.substr(pipe_pos + 1));
    }
    auto symbol_pos = command1.find('&');
    if (symbol_pos != std::string::npos) {
        command1.erase(symbol_pos);  // removes '&' symbol from first command
    }
    symbol_pos = command2.find('&');
    if (symbol_pos != std::string::npos) {
        command2.erase(symbol_pos);  // removes '&' symbol from second command
    }
    int fd[2];
    if (pipe(fd) == -1) {
        perror("smash error: pipe failed");
        return;
    }
    int first_child_pid = fork();
    if (first_child_pid == -1) {
        perror("smash error: fork failed");
        return;
    }
    if (first_child_pid == 0) { // first child
        if (setpgrp() == -1) {
            perror("smash error: setpgrp failed");
            exit(1);
        }
        int success = 0;
        if (redirection_to_stderr) {
            success = dup2(fd[PIPE_WRITE], STDERR);
        } else {
            success = dup2(fd[PIPE_WRITE], STDOUT);
        }
        if (success == -1) {
            perror("smash error: dup2 failed");
            exit(1);
        }
        if (close(fd[0]) == -1) {
            perror("smash error: close failed");
            exit(1);
        }
        if (close(fd[1]) == -1) {
            perror("smash error: close failed");
            exit(1);
        }
        shell.executeCommand(command1.c_str());
        exit(0);
    } else {
        int second_child_pid = fork();
        if (second_child_pid == -1) {
            perror("smash error: fork failed");
            return;
        }
        if (second_child_pid == 0) { // second child
            if (setpgrp() == -1) {
                perror("smash error: setpgrp failed");
                exit(1);
            }
            if (dup2(fd[PIPE_READ], STDIN) == -1) {
                perror("smash error: dup2 failed");
                exit(1);
            }
            if (close(fd[0]) == -1) {
                perror("smash error: close failed");
                exit(1);
            }
            if (close(fd[1]) == -1) {
                perror("smash error: close failed");
                exit(1);
            }
            shell.executeCommand(command2.c_str());
            exit(0);
        } else { //father
            if (close(fd[0]) == -1) {
                perror("smash error: close failed");
                return;
            }
            if (close(fd[1]) == -1) {
                perror("smash error: close failed");
                return;
            }
            int return_value1, return_value2 = 1;
            do {
                return_value1 = waitpid(first_child_pid, nullptr, WNOHANG | WUNTRACED | WCONTINUED);
                return_value2 = waitpid(second_child_pid, nullptr, WNOHANG | WUNTRACED | WCONTINUED);
            } while (return_value1 == 0 || return_value2 == 0);
            return;
        }
    }
}
/*_RedirectionCommand_*/
RedirectionCommand::RedirectionCommand(const char *cmd_line) : Command(cmd_line) {}
void RedirectionCommand::execute()
{
    SmallShell& shell = SmallShell::getInstance();
    std::string cmd_line_str = std::string(this->command_line);
    bool need_to_append = false;
    auto redirection_pos = cmd_line_str.find_first_of('>');
    if(cmd_line_str.at(redirection_pos+1) == '>'){
        need_to_append = true;
    }
    std::string command1 = _trim(cmd_line_str.substr(0,redirection_pos));
    std::string file_path;
    if(need_to_append){
        file_path = _trim(cmd_line_str.substr(redirection_pos+2));
    }
    else {
        file_path = _trim(cmd_line_str.substr(redirection_pos+1));
    }
    auto symbol_pos = command1.find('&');
    if(symbol_pos != std::string::npos) {
        command1.erase(symbol_pos);  // removes '&' symbol from command
    }
    auto out_fd = dup(STDOUT);
    if(out_fd == -1) {
        perror("smash error: dup failed");
        return;
    }
    if(close(STDOUT) == -1) {
        perror("smash error: close failed");
        return;
    }
    int opened_file_fd = 0;
    if(need_to_append){
        opened_file_fd = open(file_path.c_str(), O_CREAT | O_WRONLY | O_APPEND, 0655);
    }
    else {
        opened_file_fd = open(file_path.c_str(), O_CREAT | O_WRONLY | O_TRUNC, 0655);
    }
    if(opened_file_fd == -1){
        perror("smash error: open failed");
        if(dup2(out_fd, 1) == -1) {
            perror("smash error: dup2 failed");
            return;
        }
        if(close(out_fd) == -1) {
            perror("smash error: close failed");
            return;
        }
        return;
    }

    shell.executeCommand(command1.c_str());
    if(dup2(out_fd, 1) == -1) {
        perror("smash error: dup2 failed");
        return;
    }
    if(close(out_fd) == -1) {
        perror("smash error: close failed");
        return;
    }
}

/*_SetCoreCommand_*/
SetcoreCommand::SetcoreCommand(const char* cmd_line) : BuiltInCommand(cmd_line){}
void SetcoreCommand::execute()
{
    SmallShell& shell = SmallShell::getInstance();
    char* command_args[COMMAND_MAX_ARGS];
    int num_of_args = _parseCommandLine(this->command_line, command_args);
    bool is_argument_valid = false;
    int arg_job_id = 0;
    int arg_core_num = 0;
    if(command_args[1] != nullptr && command_args[2] != nullptr){
        try{
            arg_job_id = std::stoi(command_args[1]);
            arg_core_num = std::stoi(command_args[2]);
            is_argument_valid = true;
        } catch (...) {
            is_argument_valid = false;
        }
    }
    if(num_of_args != 3 || !is_argument_valid){
        std::cerr << "smash error: setcore: invalid arguments" << std::endl;
        return;
    }
    JobsList::JobEntry* job_ptr = nullptr;
    if(num_of_args == 1){
        job_ptr = shell.jobs_list->getLastJob(nullptr);
        if(job_ptr == nullptr){
            std::cerr << "smash error: setcore: jobs list is empty" << std::endl;
            return;
        }
    }
    else {
        job_ptr = shell.jobs_list->getJobById(arg_job_id);
        if(job_ptr == nullptr){
            std::cerr << "smash error: setcore: job-id " << arg_job_id << " does not exist" << std::endl;
            return;
        }
    }
    long num_of_cores = sysconf(_SC_NPROCESSORS_ONLN);
    if(num_of_cores == -1){
        perror("smash error: sysconf failed");
        return;
    }
    if(arg_core_num < 0 || num_of_cores < arg_core_num + 1){
        std::cerr << "smash error: setcore: invalid core number" << std::endl;
        return;
    }
    cpu_set_t core_set;
    CPU_ZERO(&core_set);
    CPU_SET(arg_core_num, &core_set);
    if(sched_setaffinity(job_ptr->pid,sizeof(core_set),&core_set)==-1)
    {
        perror("smash error: sched_setaffinity failed");
        return;
    }

}

/*_GetFileTypeCommand_*/
GetFileTypeCommand::GetFileTypeCommand(const char* cmd_line) : BuiltInCommand(cmd_line){}
void GetFileTypeCommand::execute()
{
    char* command_args[COMMAND_MAX_ARGS];
    int num_of_args = _parseCommandLine(this->command_line, command_args);
    if(num_of_args != 2){
        std::cerr << "smash error: gettype: invalid arguments" << std::endl;
        return;
    }
    string cmd_line_str = _trim(string(this->command_line));
    string path_file_str = _trim(string(command_args[1]));
    struct stat file_info;
    if(stat(path_file_str.c_str(),&file_info) == -1){
        perror("smash error: stat failed");
        return;
    }
    string file_type;
    if(S_ISREG(file_info.st_mode)){
        file_type = "regular file";
    }
    if(S_ISDIR(file_info.st_mode)){
        file_type = "directory";
    }
    if(S_ISCHR(file_info.st_mode)){
        file_type = "character device";
    }
    if(S_ISBLK(file_info.st_mode)){
        file_type = "block device";
    }
    if(S_ISFIFO(file_info.st_mode)){
        file_type = "FIFO";
    }
    if(S_ISLNK(file_info.st_mode)){
        file_type = "symbolic link";
    }
    if(S_ISSOCK(file_info.st_mode)){
        file_type = "socket";
    }
    std::cout <<  path_file_str << "'s type is " << file_type << " and takes up " << file_info.st_size << " bytes" << std::endl;
}



/*_ChmodCommand_*/
ChmodCommand::ChmodCommand(const char* cmd_line) : BuiltInCommand(cmd_line){}
void ChmodCommand::execute()
{
    //SmallShell& shell = SmallShell::getInstance();
    char* command_args[COMMAND_MAX_ARGS];
    int num_of_args = _parseCommandLine(this->command_line, command_args);
    bool is_argument_valid = false;
    mode_t new_mode = 0;
    try {
        new_mode = std::stoi(command_args[1], 0, 8);
        is_argument_valid = true;
    } catch (...) {
        is_argument_valid = false;
    }
    if(num_of_args != 3 || !is_argument_valid){
        std::cerr << "smash error: chmod: invalid arguments" << std::endl;
        return;
    }

    const char* path_to_file = command_args[2];
    if(chmod(path_to_file,new_mode) == -1){
        perror("smash error: chmod failed");
        return;
    }
}

