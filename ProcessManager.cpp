#include <iostream>
#include <csignal>
#include <cstdlib>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <cstring>

#include "cse4733/ForkException.hpp"
#include "cse4733/ProcessManager.hpp"
#include "cse4733/SignalHandlers.hpp"
#include "cse4733/SleepException.hpp"
#include "cse4733/SystemCalls.hpp"
#include "cse4733/WaitPidException.hpp"

namespace cse4733
{

    ProcessManager::ProcessManager()
        : m_counter(0),
          m_shouldTerminate(false),
          m_sleepValue(1)
    {
    }

    void ProcessManager::incrementCounter()
    {
        m_counter++;
    }

    void ProcessManager::incrementSleepValue()
    {
        m_sleepValue++;
    }

    void ProcessManager::decrementSleepValue()
    {
        m_sleepValue--;
    }

    int ProcessManager::getSleepValue() const
    {
        return m_sleepValue;
    }

    bool ProcessManager::ShouldContinueRunning() const
    {
        return !m_shouldTerminate &&
               m_counter >= 0 &&
               m_counter < 60;
    }

    void ProcessManager::Run()
    {
        /*
        TODO: Implement the Run method.
        1. Create a child process using the fork system call.
        2. If the fork failed, throw a ForkException with the message "Error occurred during fork."   
        3. If the fork returned 0, this is the child process:
        1. Register signal handlers for SIGINT, SIGUSR1, and SIGALRM.
        4.2. Output the child process ID and a message indicating that the program is running.
        4.3. While the process should continue running:
        4.3.1. Sleep for the specified duration.
        4.3.2. Output the child process ID and sleep duration.
        4.3.3. Increment the counter.
        5. If the fork returned a positive value, this is the parent process:
        5.1. Wait for the child process to terminate.
        5.2. If the wait failed, throw a WaitPidException with the message "Error occurred during waitpid."
        5.3. If the child process terminated normally, output the exit status.
        5.4. If the child process was terminated by a signal, output the signal number.
        */
        std::optional<pid_t> forkResult = SystemCalls::Fork();
        if (!forkResult.has_value()) {
            throw ForkException("Error occurred during fork.");
        }
        pid_t pid = forkResult.value();
        if (pid == 0) {
            // Child process
            std::signal(SIGINT, handleSIGINT);
            std::signal(SIGUSR1, handleSIGUSR1);
            std::signal(SIGALRM, handleSIGALRM);

            std::optional<pid_t> childPid = SystemCalls::GetPid();
            if (childPid.has_value()) {
                std::cout << "Child process with PID " << childPid.value() << " is running." << std::endl;
            } else {
                std::cout << "Failed to get PID of the child process." << std::endl;
            }

            while (ShouldContinueRunning()) {
                std::optional<unsigned int> sleepResult = SystemCalls::Sleep(m_sleepValue);
                if (!sleepResult.has_value()) {
                    throw SleepException("Error occurred during sleep.");
                }
                unsigned int sleepLeft = sleepResult.value();

                childPid = SystemCalls::GetPid();
                if (childPid.has_value()) {
                    std::cout << "Child process with PID " << childPid.value() << " slept for " << m_sleepValue 
                              << " seconds, " << sleepLeft << " seconds left to sleep." << std::endl;
                } else {
                    std::cout << "Failed to get PID of the child process." << std::endl;
                }

                incrementCounter();
            }
            exit(0); // Exit child process when done
        } else {
            // Parent process
            int status;
            std::optional<pid_t> waitResult = SystemCalls::WaitPid(pid, &status, 0);
            if (!waitResult.has_value()) {
                throw WaitPidException("Error occurred during waitpid.");
            }
            pid_t waitedPid = waitResult.value();

            if (WIFEXITED(status)) {
                int exitStatus = WEXITSTATUS(status);
                std::cout << "Child process with PID " << waitedPid << " terminated normally with exit status: " 
                          << exitStatus << std::endl;
            } else if (WIFSIGNALED(status)) {
                int termSignal = WTERMSIG(status);
                std::cout << "Child process with PID " << waitedPid << " was terminated by signal: " 
                          << termSignal << std::endl;
            }
        }
    }

} // namespace cse4733