#include <vector>
#include <errno.h>

#include <sys/param.h>
#include <sys/statfs.h>
#include <sys/uio.h>
#include <sys/mount.h>

#define MNT_UPDATE 0x00010000

int nmount(struct iovec *iov, unsigned int iovcnt, int flags) {
    int64_t ret;
    asm (
        "syscall"
        : "=a" (ret)
        : "a" (378), "D" (iov), "S" ((uint64_t)iovcnt), "d" ((int64_t)flags)
        : "rcx", "r11", "memory"
    );
    return (int)ret;
}

void build_iovec(std::vector<struct iovec>& iov, int& iovpos, const char* key, const char* val) {
    iov.at(iovpos).iov_base = const_cast<char*>(key);
	iov.at(iovpos).iov_len = strlen(key) + 1;
	iovpos++;

	iov.at(iovpos).iov_base = const_cast<char*>(val);
    if (val != NULL) {
        iov.at(iovpos).iov_len = strlen(val) + 1;
    } else {
        iov.at(iovpos).iov_len = 0;
    }
	iovpos++;
}

int remount_rw(const char* pathToRemount) {
    std::vector<struct iovec> iov(4);
    int iovpos = 0;

    build_iovec(iov, iovpos, "fstype", "exfatfs");
    build_iovec(iov, iovpos, "fspath", pathToRemount);

    int rc = nmount(iov.data(), iov.size(), MNT_UPDATE);
    return rc;
}