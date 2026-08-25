#include "executor.h"

#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>

#include <array>
#include <cstdio>
#include <cstdlib>
#include <vector>

bool tryRunBuiltin(const Stage& /*stage*/, int& /*exitCode*/) {
    // TODO(builtins): wire up cd/exit/export here. This must stay the single
    // dispatch point, called before any pipe()/fork(), since cd has to run in
    // the shell's own process rather than a forked child.
    return false;
}

void applyRedirections(const Stage& stage) {
    for (const auto& redir : stage.redirs) {
        int fd = -1;
        int targetFd = STDOUT_FILENO;

        switch (redir.type) {
            case Redirection::Type::Input:
                fd = open(redir.target.c_str(), O_RDONLY);
                targetFd = STDIN_FILENO;
                break;
            case Redirection::Type::Output:
                fd = open(redir.target.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
                targetFd = STDOUT_FILENO;
                break;
            case Redirection::Type::Append:
                fd = open(redir.target.c_str(), O_WRONLY | O_CREAT | O_APPEND, 0644);
                targetFd = STDOUT_FILENO;
                break;
        }

        if (fd < 0) {
            perror(redir.target.c_str());
            _exit(1);
        }

        dup2(fd, targetFd);
        close(fd);
    }
}

int executePipeline(const Pipeline& pipeline) {
    const size_t n = pipeline.stages.size();
    if (n == 0) return 0;

    if (n == 1) {
        int rc = 0;
        if (tryRunBuiltin(pipeline.stages[0], rc)) {
            return rc;
        }
    }

    std::vector<std::array<int, 2>> pipefds(n - 1);
    for (size_t i = 0; i < n - 1; i++) {
        if (pipe(pipefds[i].data()) < 0) {
            perror("pipe");
            return 1;
        }
    }

    std::vector<pid_t> pids;
    pids.reserve(n);

    for (size_t i = 0; i < n; i++) {
        pid_t pid = fork();
        if (pid < 0) {
            perror("fork");
            continue;
        }

        if (pid == 0) {
            if (i > 0) {
                dup2(pipefds[i - 1][0], STDIN_FILENO);
            }
            if (i < n - 1) {
                dup2(pipefds[i][1], STDOUT_FILENO);
            }

            // Close every fd of every pipe, not just the two just dup'd onto
            // 0/1: any lingering copy of a write end in any process (this
            // child included) stops downstream readers from ever seeing EOF.
            // Closing them all at once here, rather than incrementally as
            // pipes are consumed, trades a few fds staying open a little
            // longer for removing an entire class of ordering bugs.
            for (size_t k = 0; k < n - 1; k++) {
                close(pipefds[k][0]);
                close(pipefds[k][1]);
            }

            // Runs after the pipe dup2 calls so an explicit </>/>> on this
            // stage always overrides whatever the pipe wiring just set.
            applyRedirections(pipeline.stages[i]);

            std::vector<char*> argv;
            argv.reserve(pipeline.stages[i].argv.size() + 1);
            for (const auto& arg : pipeline.stages[i].argv) {
                argv.push_back(const_cast<char*>(arg.c_str()));
            }
            argv.push_back(nullptr);

            execvp(argv[0], argv.data());
            perror(argv[0]);
            _exit(127);
        }

        pids.push_back(pid);
    }

    // Second half of the same fd-leak concern: if the parent keeps any write
    // end open, the last stage's read() never sees EOF and the pipeline
    // hangs even though every child closed its own copies correctly.
    for (size_t k = 0; k < n - 1; k++) {
        close(pipefds[k][0]);
        close(pipefds[k][1]);
    }

    int lastStatus = 0;
    for (size_t idx = 0; idx < pids.size(); idx++) {
        int status = 0;
        waitpid(pids[idx], &status, 0);
        if (idx == pids.size() - 1) {
            lastStatus = WIFEXITED(status) ? WEXITSTATUS(status) : 1;
        }
    }

    return lastStatus;
}
