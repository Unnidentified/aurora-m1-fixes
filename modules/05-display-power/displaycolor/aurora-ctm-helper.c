/*
 * aurora-ctm-helper - apply a 3x3 colour matrix to the live DRM CRTC.
 *
 * The Apple display driver exposes a standard DRM CTM property but no
 * gamma LUT.  The compositor owns the DRM master file descriptor, so a
 * normal client cannot change the property.  This small system service
 * temporarily duplicates the compositor's master fd with pidfd_getfd(2),
 * updates the CTM on every active CRTC and then drops the duplicated fd
 * again.  It never keeps the master fd open while idle.
 *
 * It listens on a Unix datagram socket and only accepts messages from the
 * desktop user (uid 1000).  The per-user aurora-color-daemon computes the
 * matrix and sends it here.
 */

#define _GNU_SOURCE
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include <limits.h>
#include <signal.h>
#include <math.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <sys/syscall.h>
#include <xf86drm.h>
#include <xf86drmMode.h>
#include <drm_mode.h>

#ifndef SYS_pidfd_open
#define SYS_pidfd_open 434
#endif
#ifndef SYS_pidfd_getfd
#define SYS_pidfd_getfd 438
#endif

#define SOCKET_DIR "/run/aurora-ctm"
#define SOCKET_PATH SOCKET_DIR "/socket"
#ifndef ALLOWED_UID
#define ALLOWED_UID 1000
#endif
#define MAX_CRTCS 8
#define BLOB_RING 8

#define MSG_MAGIC 0x4155544dU /* AUTM */
#define MSG_VERSION 1U
#define CMD_SET 1U
#define CMD_RESET 2U

struct ctm_msg {
    uint32_t magic;
    uint32_t version;
    uint32_t cmd;
    uint32_t reserved;
    double matrix[9];
} __attribute__((packed));

struct reply_msg {
    int32_t ok;
    int32_t error;
} __attribute__((packed));

struct found_crtc {
    uint32_t crtc;
    uint32_t ctm_prop;
};

static volatile sig_atomic_t running = 1;
static uint32_t blob_ring[BLOB_RING];
static int blob_next;

static void on_signal(int sig)
{
    (void)sig;
    running = 0;
}

static uint64_t prop_id_for(int fd, uint32_t obj, uint32_t type, const char *name)
{
    drmModeObjectProperties *props = drmModeObjectGetProperties(fd, obj, type);
    if (!props)
        return 0;
    uint64_t found = 0;
    for (uint32_t i = 0; i < props->count_props; i++) {
        drmModePropertyRes *p = drmModeGetProperty(fd, props->props[i]);
        if (p) {
            if (strcmp(p->name, name) == 0)
                found = p->prop_id;
            drmModeFreeProperty(p);
        }
        if (found)
            break;
    }
    drmModeFreeObjectProperties(props);
    return found;
}

static uint32_t current_ctm_blob(int fd, uint32_t crtc, uint32_t prop)
{
    drmModeObjectProperties *props =
        drmModeObjectGetProperties(fd, crtc, DRM_MODE_OBJECT_CRTC);
    if (!props)
        return 0;
    uint32_t value = 0;
    for (uint32_t i = 0; i < props->count_props; i++) {
        if (props->props[i] == prop) {
            value = (uint32_t)props->prop_values[i];
            break;
        }
    }
    drmModeFreeObjectProperties(props);
    return value;
}

static bool ctm_matches(int fd, const struct found_crtc *fc, const uint64_t want[9])
{
    uint32_t blob_id = current_ctm_blob(fd, fc->crtc, fc->ctm_prop);
    if (!blob_id)
        return false;
    drmModePropertyBlobRes *blob = drmModeGetPropertyBlob(fd, blob_id);
    if (!blob)
        return false;
    bool match = false;
    if (blob->length == sizeof(uint64_t) * 9 && blob->data)
        match = memcmp(blob->data, want, sizeof(uint64_t) * 9) == 0;
    drmModeFreePropertyBlob(blob);
    return match;
}

static int find_compositor_pid(void)
{
    DIR *d = opendir("/proc");
    if (!d)
        return -1;
    struct dirent *e;
    int found = -1;
    while ((e = readdir(d))) {
        if (e->d_name[0] < '0' || e->d_name[0] > '9')
            continue;
        char path[512], comm[64];
        snprintf(path, sizeof(path), "/proc/%s/comm", e->d_name);
        int f = open(path, O_RDONLY | O_CLOEXEC);
        if (f < 0)
            continue;
        ssize_t n = read(f, comm, sizeof(comm) - 1);
        close(f);
        if (n <= 0)
            continue;
        comm[n] = 0;
        char *nl = strchr(comm, '\n');
        if (nl)
            *nl = 0;
        if (strcmp(comm, "labwc") == 0) {
            found = atoi(e->d_name);
            break;
        }
    }
    closedir(d);
    return found;
}

/*
 * Try one compositor process.  Returns 0 with *out_fd set to a duplicated
 * master fd and the active CTM-capable CRTCs filled in.
 */
static int try_pid(int pid, int *out_fd, struct found_crtc *crtcs, int *out_n)
{
    int pidfd = (int)syscall(SYS_pidfd_open, pid, 0);
    if (pidfd < 0)
        return -errno;

    char dirpath[64];
    snprintf(dirpath, sizeof(dirpath), "/proc/%d/fd", pid);
    DIR *d = opendir(dirpath);
    if (!d) {
        close(pidfd);
        return -errno;
    }

    int result = -ENODEV;
    struct dirent *e;
    while ((e = readdir(d))) {
        if (e->d_name[0] < '0' || e->d_name[0] > '9')
            continue;
        char path[PATH_MAX], link[PATH_MAX];
        snprintf(path, sizeof(path), "%s/%s", dirpath, e->d_name);
        ssize_t l = readlink(path, link, sizeof(link) - 1);
        if (l <= 0)
            continue;
        link[l] = 0;
        if (!strstr(link, "/dev/dri/card"))
            continue;
        int fd = (int)syscall(SYS_pidfd_getfd, pidfd, atoi(e->d_name), 0);
        if (fd < 0)
            continue;
        if (!drmIsMaster(fd)) {
            close(fd);
            continue;
        }

        drmModeRes *res = drmModeGetResources(fd);
        if (!res) {
            close(fd);
            continue;
        }
        int n = 0;
        for (int i = 0; i < res->count_crtcs && n < MAX_CRTCS; i++) {
            uint32_t id = res->crtcs[i];
            drmModeCrtc *crtc = drmModeGetCrtc(fd, id);
            if (!crtc)
                continue;
            bool active = crtc->buffer_id != 0 && crtc->mode_valid;
            drmModeFreeCrtc(crtc);
            if (!active)
                continue;
            uint64_t ctm = prop_id_for(fd, id, DRM_MODE_OBJECT_CRTC, "CTM");
            if (!ctm)
                continue;
            crtcs[n].crtc = id;
            crtcs[n].ctm_prop = (uint32_t)ctm;
            n++;
        }
        drmModeFreeResources(res);
        if (n > 0) {
            *out_fd = fd;
            *out_n = n;
            result = 0;
            break;
        }
        close(fd);
    }
    closedir(d);
    close(pidfd);
    return result;
}

static int apply_matrix(const double matrix[9])
{
    bool sane = true;
    for (int i = 0; i < 9; i++) {
        if (!isfinite(matrix[i]) || fabs(matrix[i]) > 8.0)
            sane = false;
    }
    if (!sane)
        return -EINVAL;

    uint64_t want[9];
    for (int i = 0; i < 9; i++)
        want[i] = (uint64_t)llround(matrix[i] * 4294967296.0);

    int pid = find_compositor_pid();
    if (pid <= 0) {
        fprintf(stderr, "aurora-ctm: labwc is not running\n");
        return -ENOENT;
    }

    int fd = -1;
    struct found_crtc crtcs[MAX_CRTCS];
    int n = 0;
    int r = try_pid(pid, &fd, crtcs, &n);
    if (r != 0) {
        fprintf(stderr, "aurora-ctm: no active CTM-capable output on pid %d (%s)\n",
                pid, strerror(-r));
        return r;
    }

    bool all_match = true;
    for (int i = 0; i < n; i++) {
        if (!ctm_matches(fd, &crtcs[i], want)) {
            all_match = false;
            break;
        }
    }
    if (all_match) {
        close(fd);
        return 0;
    }

    uint32_t blob = 0;
    r = drmModeCreatePropertyBlob(fd, want, sizeof(want), &blob);
    if (r != 0) {
        int err = -errno;
        close(fd);
        return err;
    }

    int ok = 0;
    for (int i = 0; i < n; i++) {
        if (drmModeObjectSetProperty(fd, crtcs[i].crtc, DRM_MODE_OBJECT_CRTC,
                                     crtcs[i].ctm_prop, blob) == 0)
            ok++;
        else
            fprintf(stderr, "aurora-ctm: crtc %u set failed: %s\n",
                    crtcs[i].crtc, strerror(errno));
    }

    if (ok > 0) {
        /* Release the previous handles.  The blob in current use is kept
         * alive by the CRTC state; freeing our lookup handle is safe once it
         * is more than a few generations old. */
        if (blob_ring[blob_next])
            drmModeDestroyPropertyBlob(fd, blob_ring[blob_next]);
        blob_ring[blob_next] = blob;
        blob_next = (blob_next + 1) % BLOB_RING;
        fprintf(stderr, "aurora-ctm: applied matrix on %d/%d crtc(s)\n", ok, n);
    } else {
        drmModeDestroyPropertyBlob(fd, blob);
        r = -EACCES;
    }

    close(fd);
    return r;
}

static int send_reply(int sock, const struct sockaddr_un *peer, socklen_t peerlen,
                      int32_t ok, int32_t error)
{
    struct reply_msg reply = { .ok = ok, .error = error };
    return (int)sendto(sock, &reply, sizeof(reply), 0,
                       (const struct sockaddr *)peer, peerlen);
}

int main(void)
{
    struct sigaction sa = { 0 };
    sa.sa_handler = on_signal;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGTERM, &sa, NULL);
    sigaction(SIGINT, &sa, NULL);
    signal(SIGPIPE, SIG_IGN);

    mkdir(SOCKET_DIR, 0755);
    unlink(SOCKET_PATH);

    int sock = socket(AF_UNIX, SOCK_DGRAM | SOCK_CLOEXEC, 0);
    if (sock < 0) {
        perror("socket");
        return 1;
    }
    int one = 1;
    setsockopt(sock, SOL_SOCKET, SO_PASSCRED, &one, sizeof(one));

    struct sockaddr_un addr = { 0 };
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, SOCKET_PATH, sizeof(addr.sun_path) - 1);
    if (bind(sock, (struct sockaddr *)&addr, sizeof(addr)) != 0) {
        perror("bind");
        close(sock);
        return 1;
    }
    chmod(SOCKET_PATH, 0666);
    fprintf(stderr, "aurora-ctm: listening on %s\n", SOCKET_PATH);

    while (running) {
        struct pollfd pfd = { .fd = sock, .events = POLLIN };
        int pr = poll(&pfd, 1, 1000);
        if (pr < 0) {
            if (errno == EINTR)
                continue;
            perror("poll");
            break;
        }
        if (pr == 0)
            continue;

        struct sockaddr_un peer;
        socklen_t peerlen = sizeof(peer);
        char control[CMSG_SPACE(sizeof(struct ucred))];
        struct ctm_msg msg;
        struct iovec iov = { .iov_base = &msg, .iov_len = sizeof(msg) };
        struct msghdr mh = { 0 };
        mh.msg_name = &peer;
        mh.msg_namelen = peerlen;
        mh.msg_iov = &iov;
        mh.msg_iovlen = 1;
        mh.msg_control = control;
        mh.msg_controllen = sizeof(control);

        ssize_t n = recvmsg(sock, &mh, 0);
        if (n < 0) {
            if (errno == EINTR)
                continue;
            perror("recvmsg");
            continue;
        }
        peerlen = mh.msg_namelen;

        struct ucred cred = { 0 };
        bool have_cred = false;
        for (struct cmsghdr *cm = CMSG_FIRSTHDR(&mh); cm; cm = CMSG_NXTHDR(&mh, cm)) {
            if (cm->cmsg_level == SOL_SOCKET && cm->cmsg_type == SCM_CREDENTIALS) {
                memcpy(&cred, CMSG_DATA(cm), sizeof(cred));
                have_cred = true;
            }
        }
        if (!have_cred || cred.uid != ALLOWED_UID) {
            fprintf(stderr, "aurora-ctm: rejected message from uid %u\n",
                    have_cred ? cred.uid : 99999);
            send_reply(sock, &peer, peerlen, 0, -EPERM);
            continue;
        }
        if (n != (ssize_t)sizeof(msg) || msg.magic != MSG_MAGIC ||
            msg.version != MSG_VERSION) {
            fprintf(stderr, "aurora-ctm: malformed message (size %zd)\n", n);
            send_reply(sock, &peer, peerlen, 0, -EINVAL);
            continue;
        }

        int r;
        double matrix[9];
        memcpy(matrix, msg.matrix, sizeof(matrix));
        if (msg.cmd == CMD_RESET) {
            static const double identity[9] = { 1, 0, 0, 0, 1, 0, 0, 0, 1 };
            r = apply_matrix(identity);
        } else if (msg.cmd == CMD_SET) {
            r = apply_matrix(matrix);
        } else {
            r = -EINVAL;
        }

        if (r != 0)
            fprintf(stderr, "aurora-ctm: request failed: %s\n", strerror(-r));
        send_reply(sock, &peer, peerlen, r == 0 ? 1 : 0, r);
    }

    unlink(SOCKET_PATH);
    close(sock);
    return 0;
}
