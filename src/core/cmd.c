#include "shic/core/cmd.h"
#include "shic/error/error.h"
#include <sys/wait.h>
#include <unistd.h>

bool cmd_runCapture(char *const *argv, int fd, String *buf) {
	string_clear(*buf);

	int fds[2];
	if (pipe(fds) < 0) {
		error_setViaErrno("pipe");
		return false;
	}

	pid_t pid = fork();
	if (pid < 0) {
		error_setViaErrno("fork");
		close(fds[0]);
		close(fds[1]);
		return false;
	}

	if (pid == 0) {
		close(fds[0]);
		dup2(fds[1], fd);
		close(fds[1]);
		execvp(argv[0], argv);
		error_set("couldn't execute '{}'", argv[0]);
		_exit(127);
	}

	close(fds[1]);

	ssize_t n;
	char readBuf[4096];
	while (true) {
		n = read(fds[0], readBuf, sizeof(readBuf));
		if (n < 0) {
			close(fds[0]);
			error_setViaErrno("read");
			return false;
		}
		if (!n)
			break ;	
		string_appendCstr(buf, readBuf, n);
	}
	close(fds[0]);

	int status;
	if (waitpid(pid, &status, 0) < 0) {
		error_setViaErrno("waitpid");
		return false;
	}
	return WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

bool cmd_run(char *const *argv) {
	pid_t pid = fork();
	if (pid < 0) {
		error_setViaErrno("fork");
		return false;
	}

	if (pid == 0) {
		execvp(argv[0], argv);
		_exit(127);
	}

	int status;
	if (waitpid(pid, &status, 0) < 0) {
		error_setViaErrno("waitpid");
		return false;
	}
	return WIFEXITED(status) && WEXITSTATUS(status) == 0;
}
