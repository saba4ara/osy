#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <fcntl.h>
#include <sched.h>
#include <sys/wait.h>
#include <sys/mount.h>
#include <sys/syscall.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <net/if.h>

int write_file(const char* path, const char* content) {
	int fd = open(path, O_WRONLY);
	if (fd < 0) {
		perror("open");
		fprintf(stderr, "%s\n", path);
		return -1;
	}

	size_t len = strlen(content);
	ssize_t written = write(fd, content, len);	
	if (written != (ssize_t)len) {	
		perror(path);
		if (close(fd) < 0) {
			perror("close");
			return -1;
		}
		return -1;
	}

	if (close(fd) < 0) {
		perror("close");
		return -1;
	}

	return 0;
}

int setup_loopback(void) {
	int sock = socket(AF_INET, SOCK_DGRAM, 0);
	if (sock < 0) {
		perror("socket");
		return -1;
	}

	struct ifreq ifr;
	memset(&ifr, 0, sizeof(ifr));

	snprintf(ifr.ifr_name, sizeof(ifr.ifr_name), "%s", "lo");
	// strncpy(ifr.ifr_name, "lo", IFNAMSIZ - 1);

	if (ioctl(sock, SIOCGIFFLAGS, &ifr) < 0) {
		perror("SIOCGIFFLAGS");
		if (close(sock) < 0) {
			perror("close");
			return -1;
		}
		return -1;
	}

	ifr.ifr_flags |= IFF_UP;
	
	if (ioctl(sock, SIOCSIFFLAGS, &ifr) < 0) {
		perror("SIOCSIFFLAGS");
		if (close(sock) < 0) {
			perror("close");
			return -1;
		}
		return -1;
	}
	
	if (close(sock) < 0) {
		perror("close");
		return -1;
	}

	return 0;
}

int main (void) {
	uid_t host_uid = getuid();
	gid_t host_gid = getgid();

	if (unshare(CLONE_NEWUSER | CLONE_NEWNS | CLONE_NEWPID | CLONE_NEWNET | CLONE_NEWUTS) < 0) {
		perror("unshare");
		return 1;
	}

	// fprintf(stderr, "DEBUG: before uid = %u, gid = %u\n", getuid(), getgid());

	if (write_file("/proc/self/setgroups", "deny") < 0) return 1;

	char buf[64];
	snprintf(buf, sizeof(buf), "0 %u 1\n", (unsigned int)host_uid);
	if (write_file("/proc/self/uid_map", buf) < 0) return 1;

	snprintf(buf, sizeof(buf), "0 %u 1\n", (unsigned int)host_gid);
	if (write_file("/proc/self/gid_map", buf) < 0) return 1;
		
	// fprintf(stderr, "DEBUG: after uid = %u, gid = %u\n", getuid(), getgid());

	pid_t child_pid = fork();
	if (child_pid < 0) {
		perror("fork");
		return 1;
	}

	// in child process
	if (child_pid == 0) {
		// fprintf(stderr, "im child %d now\n", getpid());

		// mounting file system
		if (mount(NULL, "/", NULL, MS_REC | MS_PRIVATE, NULL) < 0) {
			perror("1st mount");
			_exit(1);
		}
		
		if (mount("rootfs", "rootfs", NULL, MS_BIND | MS_REC, NULL) < 0) {
			perror("2nd mount");
			_exit(1);
		}
		
		if (mount("proc", "rootfs/proc", "proc", 0, NULL) < 0) {
			perror("3rd mount");
			_exit(1);
		}

		if (chdir("rootfs") < 0) {
			perror("chdir to rootfs");
			_exit(1);
		}

		if (syscall(SYS_pivot_root, ".", ".") < 0) {
			perror("syscall");
			_exit(1);
		}

		if (umount2(".", MNT_DETACH) < 0) {
			perror("umount2");
			_exit(1);
		}

		if (chdir("/") < 0) {
			perror("chdir to /");
			_exit(1);
		}
	
		if (setenv("PATH", "/bin:/sbin:/usr/bin:/usr/sbin", 1) <0 ) {
			perror("setenv");
			_exit(1);
		}

		// network settings
		if (setup_loopback() < 0) {
			_exit(1);
		}

		// additionally
		if (sethostname("container", 9) < 0) {
			perror("sethostname");
			_exit(1);
		}

		// shell exec
		char* args[] = {"/bin/sh", NULL};
		execv("/bin/sh", args);
		perror("execv");
		_exit(1);
	}

	int status;
	if (waitpid(child_pid, &status, 0) < 0) {
		perror("waitpid");
		return 1;
	}

	if (WIFEXITED(status)) return WEXITSTATUS(status);
	if (WIFSIGNALED(status)) return 128 + WTERMSIG(status);	

	return 0;
}

