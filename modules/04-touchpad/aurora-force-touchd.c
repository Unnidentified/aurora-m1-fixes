#define _GNU_SOURCE
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <linux/hidraw.h>
#include <linux/input.h>
#include <linux/uinput.h>
#include <math.h>
#include <poll.h>
#include <pthread.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>

#define MAX_SLOTS 16
#define MAX_FRAME_EVENTS 256
#define MAX_CLIENTS 16
#define HAPTIC_QUEUE_CAP 16
#define CONFIG_PATH "/etc/aurora-trackpad/force-touch.conf"
#define RUN_DIR "/run/aurora-trackpad"
#define SOCK_PATH "/run/aurora-trackpad/live.sock"

#ifndef KEY_FORCE_CLICK
#define KEY_FORCE_CLICK 358
#endif

static volatile sig_atomic_t g_running = 1;
static volatile sig_atomic_t g_reload = 0;
static volatile sig_atomic_t g_reassert_mode = 0;

static void on_sigterm(int sig) { (void)sig; g_running = 0; }
static void on_sighup(int sig) { (void)sig; g_reload = 1; }
static void on_sigusr1(int sig) { (void)sig; g_reassert_mode = 1; }

static uint64_t now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
}

static void write_best_effort(int fd, const void *buf, size_t len) {
    ssize_t r = write(fd, buf, len);
    (void)r;
}

struct force_config {
    double press_threshold;
    double release_threshold;
    double filter_alpha;
    int cooldown_ms;
    int collective_num;
    int collective_den;
    int motion_suppression;
    double motion_boost_scale;
    int palm_filter;
    int palm_major_max;

    int deep_enabled;
    double deep_threshold;
    double deep_release_threshold;
    int deep_emit_key;

    int detents_enabled;
    double detent_step;

    int press_strength;
    int press_softness;
    int release_enabled;
    int release_strength;
    int release_softness;
    int deep_strength;
    int deep_softness;
    int detent_strength;

    int tone_amp[3];
    int tone_type[3];
    int tone_delay[3];
    int tone_dur[3];
    int tone_freq[3];
    double deep_tone_mul;
};

static int clamp_int(int v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}
static double clamp_dbl(double v, double lo, double hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

static void config_defaults(struct force_config *c) {
    memset(c, 0, sizeof(*c));
    c->press_threshold = 85.0;
    c->release_threshold = 50.0;
    c->filter_alpha = 0.75;
    c->cooldown_ms = 25;
    c->collective_num = 3;
    c->collective_den = 2;
    c->motion_suppression = 1;
    c->motion_boost_scale = 1.0;
    c->palm_filter = 1;
    c->palm_major_max = 1600;

    c->deep_enabled = 0;
    c->deep_threshold = 480.0;
    c->deep_release_threshold = 340.0;
    c->deep_emit_key = 1;

    c->detents_enabled = 0;
    c->detent_step = 120.0;

    c->press_strength = 6;
    c->press_softness = 168;
    c->release_enabled = 1;
    c->release_strength = 3;
    c->release_softness = 144;
    c->deep_strength = 12;
    c->deep_softness = 168;
    c->detent_strength = 14;

    /* Actuator_10 ID2 partials, amps default 0 (macOS Light crisp click) */
    c->tone_type[0] = 3; c->tone_amp[0] = 0; c->tone_delay[0] = 0x22; c->tone_dur[0] = 0x48; c->tone_freq[0] = 0x49;
    c->tone_type[1] = 1; c->tone_amp[1] = 0; c->tone_delay[1] = 0x60; c->tone_dur[1] = 0x17; c->tone_freq[1] = 0x2d;
    c->tone_type[2] = 3; c->tone_amp[2] = 0; c->tone_delay[2] = 0x18; c->tone_dur[2] = 0x32; c->tone_freq[2] = 0x1e;
    c->deep_tone_mul = 0.0;
}

static void config_load(struct force_config *c, const char *path) {
    config_defaults(c);
    FILE *f = fopen(path, "r");
    if (!f) return;

    char line[256];
    while (fgets(line, sizeof(line), f)) {
        char *s = line;
        while (*s && isspace((unsigned char)*s)) s++;
        if (*s == '\0' || *s == '#') continue;
        char *eq = strchr(s, '=');
        if (!eq) continue;
        *eq = '\0';
        char *k = s;
        char *v = eq + 1;
        char *ke = k + strlen(k);
        while (ke > k && isspace((unsigned char)ke[-1])) *--ke = '\0';
        while (*v && isspace((unsigned char)*v)) v++;
        char *ve = v + strlen(v);
        while (ve > v && isspace((unsigned char)ve[-1])) *--ve = '\0';

        if (!strcmp(k, "press_threshold")) c->press_threshold = clamp_dbl(atof(v), 25.0, 1200.0);
        else if (!strcmp(k, "release_threshold")) c->release_threshold = clamp_dbl(atof(v), 10.0, 1100.0);
        else if (!strcmp(k, "filter_alpha")) c->filter_alpha = clamp_dbl(atof(v), 0.15, 1.0);
        else if (!strcmp(k, "cooldown_ms")) c->cooldown_ms = clamp_int(atoi(v), 0, 300);
        else if (!strcmp(k, "motion_suppression")) c->motion_suppression = atoi(v) ? 1 : 0;
        else if (!strcmp(k, "motion_boost_scale")) c->motion_boost_scale = clamp_dbl(atof(v), 0.0, 2.5);
        else if (!strcmp(k, "palm_filter")) c->palm_filter = atoi(v) ? 1 : 0;
        else if (!strcmp(k, "palm_major_max")) c->palm_major_max = clamp_int(atoi(v), 400, 5000);
        else if (!strcmp(k, "deep_enabled")) c->deep_enabled = atoi(v) ? 1 : 0;
        else if (!strcmp(k, "deep_threshold")) c->deep_threshold = clamp_dbl(atof(v), 150.0, 3000.0);
        else if (!strcmp(k, "deep_release_threshold")) c->deep_release_threshold = clamp_dbl(atof(v), 80.0, 2800.0);
        else if (!strcmp(k, "deep_emit_key")) c->deep_emit_key = atoi(v) ? 1 : 0;
        else if (!strcmp(k, "detents_enabled")) c->detents_enabled = atoi(v) ? 1 : 0;
        else if (!strcmp(k, "detent_step")) c->detent_step = clamp_dbl(atof(v), 40.0, 600.0);
        else if (!strcmp(k, "press_strength")) c->press_strength = clamp_int(atoi(v), 0, 255);
        else if (!strcmp(k, "press_softness")) c->press_softness = clamp_int(atoi(v), 1, 255);
        else if (!strcmp(k, "release_enabled")) c->release_enabled = atoi(v) ? 1 : 0;
        else if (!strcmp(k, "release_strength")) c->release_strength = clamp_int(atoi(v), 0, 255);
        else if (!strcmp(k, "release_softness")) c->release_softness = clamp_int(atoi(v), 1, 255);
        else if (!strcmp(k, "deep_strength")) c->deep_strength = clamp_int(atoi(v), 0, 255);
        else if (!strcmp(k, "deep_softness")) c->deep_softness = clamp_int(atoi(v), 1, 255);
        else if (!strcmp(k, "detent_strength")) c->detent_strength = clamp_int(atoi(v), 0, 255);
        else if (!strcmp(k, "deep_tone_mul")) c->deep_tone_mul = clamp_dbl(atof(v), 0.0, 2.0);
        else if (!strcmp(k, "tone0_amp")) c->tone_amp[0] = clamp_int(atoi(v), 0, 64);
        else if (!strcmp(k, "tone1_amp")) c->tone_amp[1] = clamp_int(atoi(v), 0, 64);
        else if (!strcmp(k, "tone2_amp")) c->tone_amp[2] = clamp_int(atoi(v), 0, 64);
        else if (!strcmp(k, "tone0_type")) c->tone_type[0] = clamp_int(atoi(v), 1, 3);
        else if (!strcmp(k, "tone1_type")) c->tone_type[1] = clamp_int(atoi(v), 1, 3);
        else if (!strcmp(k, "tone2_type")) c->tone_type[2] = clamp_int(atoi(v), 1, 3);
        else if (!strcmp(k, "tone0_freq")) c->tone_freq[0] = clamp_int(atoi(v), 1, 255);
        else if (!strcmp(k, "tone1_freq")) c->tone_freq[1] = clamp_int(atoi(v), 1, 255);
        else if (!strcmp(k, "tone2_freq")) c->tone_freq[2] = clamp_int(atoi(v), 1, 255);
        else if (!strcmp(k, "tone0_delay")) c->tone_delay[0] = clamp_int(atoi(v), 0, 255);
        else if (!strcmp(k, "tone1_delay")) c->tone_delay[1] = clamp_int(atoi(v), 0, 255);
        else if (!strcmp(k, "tone2_delay")) c->tone_delay[2] = clamp_int(atoi(v), 0, 255);
        else if (!strcmp(k, "tone0_dur")) c->tone_dur[0] = clamp_int(atoi(v), 1, 255);
        else if (!strcmp(k, "tone1_dur")) c->tone_dur[1] = clamp_int(atoi(v), 1, 255);
        else if (!strcmp(k, "tone2_dur")) c->tone_dur[2] = clamp_int(atoi(v), 1, 255);
    }
    fclose(f);

    if (c->release_threshold >= c->press_threshold)
        c->release_threshold = fmax(10.0, c->press_threshold - 10.0);
    if (c->deep_threshold <= c->press_threshold + 40.0)
        c->deep_threshold = c->press_threshold + 60.0;
    if (c->deep_release_threshold >= c->deep_threshold)
        c->deep_release_threshold = fmax(c->press_threshold, c->deep_threshold - 40.0);
}

static bool read_sys_str(const char *path, char *out, size_t sz) {
    FILE *f = fopen(path, "r");
    if (!f) return false;
    if (!fgets(out, (int)sz, f)) { fclose(f); return false; }
    fclose(f);
    size_t len = strlen(out);
    while (len > 0 && isspace((unsigned char)out[len - 1])) out[--len] = '\0';
    return true;
}

static int find_physical_trackpad(char *dev_out, size_t dev_sz) {
    DIR *d = opendir("/sys/class/input");
    if (!d) return -1;
    struct dirent *de;
    while ((de = readdir(d))) {
        if (strncmp(de->d_name, "event", 5) != 0) continue;
        char base[384], probe[512], name[128], vid[32], pid[32], bus[32];
        snprintf(base, sizeof(base), "/sys/class/input/%.255s/device", de->d_name);
        snprintf(probe, sizeof(probe), "%s/name", base);
        if (!read_sys_str(probe, name, sizeof(name))) continue;
        if (strcmp(name, "Apple SPI Trackpad") != 0) continue;
        snprintf(probe, sizeof(probe), "%s/id/vendor", base);
        if (!read_sys_str(probe, vid, sizeof(vid))) continue;
        snprintf(probe, sizeof(probe), "%s/id/product", base);
        if (!read_sys_str(probe, pid, sizeof(pid))) continue;
        snprintf(probe, sizeof(probe), "%s/id/bustype", base);
        if (!read_sys_str(probe, bus, sizeof(bus))) continue;
        if (strtol(vid, NULL, 16) != 0x05ac || strtol(pid, NULL, 16) != 0x0342 || strtol(bus, NULL, 16) != BUS_SPI) continue;

        char node[384];
        snprintf(node, sizeof(node), "/dev/input/%.255s", de->d_name);
        int fd = open(node, O_RDONLY | O_NONBLOCK);
        if (fd < 0) continue;
        unsigned long absbits[(ABS_MAX / 8 / sizeof(long)) + 2] = {0};
        if (ioctl(fd, EVIOCGBIT(EV_ABS, sizeof(absbits)), absbits) >= 0) {
            int bit_idx = ABS_MT_PRESSURE / (int)(8 * sizeof(long));
            int bit_off = ABS_MT_PRESSURE % (int)(8 * sizeof(long));
            if (absbits[bit_idx] & (1UL << bit_off)) {
                snprintf(dev_out, dev_sz, "%s", node);
                closedir(d);
                return fd;
            }
        }
        close(fd);
    }
    closedir(d);
    return -1;
}

static int find_actuator_hidraw(char *dev_out, size_t dev_sz) {
    DIR *d = opendir("/sys/class/hidraw");
    if (!d) return -1;
    struct dirent *de;
    while ((de = readdir(d))) {
        if (strncmp(de->d_name, "hidraw", 6) != 0) continue;
        char uev_path[512];
        snprintf(uev_path, sizeof(uev_path), "/sys/class/hidraw/%.255s/device/uevent", de->d_name);
        FILE *f = fopen(uev_path, "r");
        if (!f) continue;
        char line[256];
        bool ok_name = false, ok_id = false;
        while (fgets(line, sizeof(line), f)) {
            if (strstr(line, "HID_NAME=Apple SPI Actuator")) ok_name = true;
            if (strstr(line, "HID_ID=001C:000005AC:00000342")) ok_id = true;
        }
        fclose(f);
        if (ok_name && ok_id) {
            snprintf(dev_out, dev_sz, "/dev/%.255s", de->d_name);
            /* Blocking FD dedicated to the async haptic worker thread */
            int fd = open(dev_out, O_RDWR);
            if (fd >= 0) {
                closedir(d);
                return fd;
            }
        }
    }
    closedir(d);
    return -1;
}

static int set_actuator_host_mode(int hfd, bool host_mode) {
    unsigned char buf[2] = { 0x21, host_mode ? 0x01 : 0x00 };
    return ioctl(hfd, HIDIOCSFEATURE(sizeof(buf)), buf);
}

/* Async haptic worker queue so SPI HID writes never stall input frame forwarding */
struct haptic_msg {
    unsigned char bytes[20];
    size_t len;
};

struct haptic_queue {
    pthread_mutex_t mu;
    pthread_cond_t cv;
    struct haptic_msg items[HAPTIC_QUEUE_CAP];
    int head;
    int tail;
    int count;
    int hid_fd;
    bool stop;
    bool reassert;
};

static struct haptic_queue g_hq = {
    .mu = PTHREAD_MUTEX_INITIALIZER,
    .cv = PTHREAD_COND_INITIALIZER,
    .hid_fd = -1,
};

static void enqueue_haptic(const unsigned char *bytes, size_t len) {
    if (len == 0 || len > sizeof(g_hq.items[0].bytes)) return;
    pthread_mutex_lock(&g_hq.mu);
    if (g_hq.count == HAPTIC_QUEUE_CAP) {
        g_hq.head = (g_hq.head + 1) % HAPTIC_QUEUE_CAP;
        g_hq.count--;
    }
    struct haptic_msg *m = &g_hq.items[g_hq.tail];
    memcpy(m->bytes, bytes, len);
    m->len = len;
    g_hq.tail = (g_hq.tail + 1) % HAPTIC_QUEUE_CAP;
    g_hq.count++;
    pthread_cond_signal(&g_hq.cv);
    pthread_mutex_unlock(&g_hq.mu);
}

static void *haptic_worker(void *arg) {
    (void)arg;
    for (;;) {
        pthread_mutex_lock(&g_hq.mu);
        while (!g_hq.stop && g_hq.count == 0 && !g_hq.reassert)
            pthread_cond_wait(&g_hq.cv, &g_hq.mu);

        if (g_hq.stop && g_hq.count == 0) {
            pthread_mutex_unlock(&g_hq.mu);
            break;
        }
        bool do_reassert = g_hq.reassert;
        g_hq.reassert = false;

        struct haptic_msg m = { .len = 0 };
        if (g_hq.count > 0) {
            m = g_hq.items[g_hq.head];
            g_hq.head = (g_hq.head + 1) % HAPTIC_QUEUE_CAP;
            g_hq.count--;
        }
        int hfd = g_hq.hid_fd;
        pthread_mutex_unlock(&g_hq.mu);

        if (do_reassert && hfd >= 0)
            (void)set_actuator_host_mode(hfd, true);
        if (m.len > 0 && hfd >= 0)
            write_best_effort(hfd, m.bytes, m.len);
    }
    return NULL;
}

static void play_press(const struct force_config *c) {
    if (c->press_strength <= 0) return;
    unsigned char msg[19] = {
        0x53, 0x01, (unsigned char)c->press_strength, (unsigned char)c->press_softness,
        (unsigned char)c->tone_type[0], (unsigned char)c->tone_amp[0], (unsigned char)c->tone_delay[0], (unsigned char)c->tone_dur[0], (unsigned char)c->tone_freq[0],
        (unsigned char)c->tone_type[1], (unsigned char)c->tone_amp[1], (unsigned char)c->tone_delay[1], (unsigned char)c->tone_dur[1], (unsigned char)c->tone_freq[1],
        (unsigned char)c->tone_type[2], (unsigned char)c->tone_amp[2], (unsigned char)c->tone_delay[2], (unsigned char)c->tone_dur[2], (unsigned char)c->tone_freq[2],
    };
    enqueue_haptic(msg, sizeof(msg));
}

static void play_release(const struct force_config *c) {
    int s = c->release_enabled ? c->release_strength : 0;
    unsigned char msg[4] = { 0x53, 0x01, (unsigned char)s, (unsigned char)c->release_softness };
    enqueue_haptic(msg, sizeof(msg));
}

static void play_deep(const struct force_config *c) {
    if (c->deep_strength <= 0) return;
    unsigned char t0 = (unsigned char)clamp_int((int)lrint(8.0 * c->deep_tone_mul), 0, 64);
    unsigned char t1 = (unsigned char)clamp_int((int)lrint(3.0 * c->deep_tone_mul), 0, 64);
    unsigned char msg[14] = {
        0x53, 0x01, (unsigned char)c->deep_strength, (unsigned char)c->deep_softness,
        0x01, t0, 0x18, 0x18, 0x4f,
        0x02, t1, 0x60, 0x0c, 0x25,
    };
    enqueue_haptic(msg, sizeof(msg));
}

static void play_detent(const struct force_config *c) {
    if (c->detent_strength <= 0) return;
    unsigned char msg[9] = {
        0x53, 0x01, 0x00, 0x90,
        0x01, (unsigned char)c->detent_strength, 0x00, 0x73, 0xf0,
    };
    enqueue_haptic(msg, sizeof(msg));
}

static int create_virtual_touchpad(int src_fd, int *res_x_out, int *res_y_out) {
    int ufd = open("/dev/uinput", O_WRONLY | O_NONBLOCK);
    if (ufd < 0) return -1;

    (void)ioctl(ufd, UI_SET_PHYS, "spi2.0/aurora-ft");

    unsigned long keybits[(KEY_MAX / 8 / sizeof(long)) + 2] = {0};
    if (ioctl(src_fd, EVIOCGBIT(EV_KEY, sizeof(keybits)), keybits) >= 0) {
        ioctl(ufd, UI_SET_EVBIT, EV_KEY);
        for (int c = 0; c < KEY_CNT; c++) {
            if (keybits[c / (8 * sizeof(long))] & (1UL << (c % (8 * sizeof(long)))))
                ioctl(ufd, UI_SET_KEYBIT, c);
        }
    }

    unsigned long mscbits[4] = {0};
    if (ioctl(src_fd, EVIOCGBIT(EV_MSC, sizeof(mscbits)), mscbits) >= 0) {
        ioctl(ufd, UI_SET_EVBIT, EV_MSC);
        for (int c = 0; c < MSC_CNT; c++) {
            if (mscbits[c / (8 * sizeof(long))] & (1UL << (c % (8 * sizeof(long)))))
                ioctl(ufd, UI_SET_MSCBIT, c);
        }
    }

    unsigned long propbits[4] = {0};
    if (ioctl(src_fd, EVIOCGPROP(sizeof(propbits)), propbits) >= 0) {
        for (int c = 0; c < INPUT_PROP_CNT; c++) {
            if (propbits[c / (8 * sizeof(long))] & (1UL << (c % (8 * sizeof(long)))))
                ioctl(ufd, UI_SET_PROPBIT, c);
        }
    }

    unsigned long absbits[(ABS_MAX / 8 / sizeof(long)) + 2] = {0};
    if (ioctl(src_fd, EVIOCGBIT(EV_ABS, sizeof(absbits)), absbits) >= 0) {
        ioctl(ufd, UI_SET_EVBIT, EV_ABS);
        for (int c = 0; c < ABS_CNT; c++) {
            if (!(absbits[c / (8 * sizeof(long))] & (1UL << (c % (8 * sizeof(long))))))
                continue;
            struct uinput_abs_setup aset;
            memset(&aset, 0, sizeof(aset));
            aset.code = (uint16_t)c;
            if (ioctl(src_fd, EVIOCGABS(c), &aset.absinfo) < 0) continue;
            /* Always initialize virtual axis value cleanly at 0 (especially ABS_MT_SLOT) */
            aset.absinfo.value = 0;
            if (c == ABS_MT_POSITION_X && res_x_out) *res_x_out = aset.absinfo.resolution > 0 ? aset.absinfo.resolution : 99;
            if (c == ABS_MT_POSITION_Y && res_y_out) *res_y_out = aset.absinfo.resolution > 0 ? aset.absinfo.resolution : 98;
            ioctl(ufd, UI_ABS_SETUP, &aset);
        }
    }

    struct uinput_setup us;
    memset(&us, 0, sizeof(us));
    snprintf(us.name, UINPUT_MAX_NAME_SIZE, "Aurora Force Touch Trackpad");
    us.id.bustype = BUS_SPI;
    us.id.vendor = 0x05ac;
    us.id.product = 0x0342;
    us.id.version = 0x0352;
    if (ioctl(ufd, UI_DEV_SETUP, &us) < 0 || ioctl(ufd, UI_DEV_CREATE) < 0) {
        close(ufd);
        return -1;
    }
    return ufd;
}

static int create_virtual_deep_device(void) {
    int ufd = open("/dev/uinput", O_WRONLY | O_NONBLOCK);
    if (ufd < 0) return -1;
    ioctl(ufd, UI_SET_EVBIT, EV_KEY);
    ioctl(ufd, UI_SET_KEYBIT, KEY_FORCE_CLICK);
    struct uinput_setup us;
    memset(&us, 0, sizeof(us));
    snprintf(us.name, UINPUT_MAX_NAME_SIZE, "Aurora Force Touch Deep Click");
    us.id.bustype = BUS_SPI;
    us.id.vendor = 0x05ac;
    us.id.product = 0x0342;
    us.id.version = 0x0352;
    if (ioctl(ufd, UI_DEV_SETUP, &us) < 0 || ioctl(ufd, UI_DEV_CREATE) < 0) {
        close(ufd);
        return -1;
    }
    return ufd;
}

struct slot_state {
    int tracking_id;
    int32_t x;
    int32_t y;
    int32_t origin_x;
    int32_t origin_y;
    int32_t prev_x;
    int32_t prev_y;
    int32_t pressure;
    int32_t major;
    int32_t minor;
    int32_t tool_type;
    bool known;
};

struct force_engine {
    double filt_max;
    double filt_top2;
    bool button_down;
    bool deep_down;
    bool collective;
    uint64_t last_release_ns;
    int last_detent_idx;

    uint64_t last_frame_ns;
    uint64_t single_decay_start_ns;
    double single_peak_boost;
    double single_boost;
    uint64_t gesture_hold_until_ns;
    double gesture_boost;
    double press_boost;
    double stationary_pressure;
    int prev_active_count;
    int last_speed_mm_s;
};

static double delta_mm(int32_t a, int32_t b, int res) {
    if (res <= 0) return 0.0;
    return fabs((double)a - (double)b) / (double)res;
}

static void engine_reanchor(struct force_engine *fe, struct slot_state slots[MAX_SLOTS]) {
    for (int i = 0; i < MAX_SLOTS; i++) {
        if (slots[i].tracking_id >= 0) {
            slots[i].origin_x = slots[i].x;
            slots[i].origin_y = slots[i].y;
        }
    }
    fe->single_boost = 0.0;
    fe->single_peak_boost = 0.0;
    fe->single_decay_start_ns = 0;
    fe->gesture_boost = 0.0;
    fe->gesture_hold_until_ns = 0;
    fe->press_boost = 0.0;
}

static void resync_slots_from_kernel(int evfd, struct slot_state slots[MAX_SLOTS], int *cur_slot) {
    struct input_absinfo slot_ai;
    if (ioctl(evfd, EVIOCGABS(ABS_MT_SLOT), &slot_ai) >= 0)
        *cur_slot = clamp_int(slot_ai.value, 0, MAX_SLOTS - 1);

    struct { uint32_t code; int32_t values[MAX_SLOTS]; } req;
    const uint32_t codes[] = {
        ABS_MT_TRACKING_ID, ABS_MT_POSITION_X, ABS_MT_POSITION_Y,
        ABS_MT_PRESSURE, ABS_MT_TOUCH_MAJOR, ABS_MT_TOUCH_MINOR, ABS_MT_TOOL_TYPE
    };
    for (size_t c = 0; c < sizeof(codes) / sizeof(codes[0]); c++) {
        memset(&req, 0, sizeof(req));
        req.code = codes[c];
        if (ioctl(evfd, EVIOCGMTSLOTS(sizeof(req)), &req) < 0) continue;
        for (int s = 0; s < MAX_SLOTS; s++) {
            switch (codes[c]) {
                case ABS_MT_TRACKING_ID:
                    slots[s].tracking_id = req.values[s];
                    slots[s].known = (req.values[s] >= 0);
                    break;
                case ABS_MT_POSITION_X: slots[s].x = slots[s].origin_x = slots[s].prev_x = req.values[s]; break;
                case ABS_MT_POSITION_Y: slots[s].y = slots[s].origin_y = slots[s].prev_y = req.values[s]; break;
                case ABS_MT_PRESSURE: slots[s].pressure = req.values[s]; break;
                case ABS_MT_TOUCH_MAJOR: slots[s].major = req.values[s]; break;
                case ABS_MT_TOUCH_MINOR: slots[s].minor = req.values[s]; break;
                case ABS_MT_TOOL_TYPE: slots[s].tool_type = req.values[s]; break;
            }
        }
    }
}

static void append_ev(struct input_event *buf, int *idx, int cap,
                      uint16_t type, uint16_t code, int32_t value) {
    if (*idx >= cap) return;
    memset(&buf[*idx], 0, sizeof(buf[*idx]));
    buf[*idx].type = type;
    buf[*idx].code = code;
    buf[*idx].value = value;
    (*idx)++;
}

static void sync_active_slots_to_uinput(int ufd, struct slot_state slots[MAX_SLOTS], int *ui_slot) {
    struct input_event init_ev[MAX_SLOTS * 8 + 8];
    int n = 0;
    int cnt = 0;
    for (int s = 0; s < MAX_SLOTS; s++) {
        if (slots[s].tracking_id < 0) continue;
        append_ev(init_ev, &n, (int)(sizeof(init_ev) / sizeof(init_ev[0])), EV_ABS, ABS_MT_SLOT, s);
        append_ev(init_ev, &n, (int)(sizeof(init_ev) / sizeof(init_ev[0])), EV_ABS, ABS_MT_TRACKING_ID, slots[s].tracking_id);
        append_ev(init_ev, &n, (int)(sizeof(init_ev) / sizeof(init_ev[0])), EV_ABS, ABS_MT_TOOL_TYPE, slots[s].tool_type);
        append_ev(init_ev, &n, (int)(sizeof(init_ev) / sizeof(init_ev[0])), EV_ABS, ABS_MT_POSITION_X, slots[s].x);
        append_ev(init_ev, &n, (int)(sizeof(init_ev) / sizeof(init_ev[0])), EV_ABS, ABS_MT_POSITION_Y, slots[s].y);
        append_ev(init_ev, &n, (int)(sizeof(init_ev) / sizeof(init_ev[0])), EV_ABS, ABS_MT_PRESSURE, slots[s].pressure);
        append_ev(init_ev, &n, (int)(sizeof(init_ev) / sizeof(init_ev[0])), EV_ABS, ABS_MT_TOUCH_MAJOR, slots[s].major);
        append_ev(init_ev, &n, (int)(sizeof(init_ev) / sizeof(init_ev[0])), EV_ABS, ABS_MT_TOUCH_MINOR, slots[s].minor);
        *ui_slot = s;
        cnt++;
    }
    if (cnt > 0) {
        append_ev(init_ev, &n, (int)(sizeof(init_ev) / sizeof(init_ev[0])), EV_KEY, BTN_TOUCH, 1);
        append_ev(init_ev, &n, (int)(sizeof(init_ev) / sizeof(init_ev[0])), EV_KEY, BTN_TOOL_FINGER, cnt == 1 ? 1 : 0);
        if (cnt == 2) append_ev(init_ev, &n, (int)(sizeof(init_ev) / sizeof(init_ev[0])), EV_KEY, BTN_TOOL_DOUBLETAP, 1);
        append_ev(init_ev, &n, (int)(sizeof(init_ev) / sizeof(init_ev[0])), EV_SYN, SYN_REPORT, 0);
        write_best_effort(ufd, init_ev, (size_t)n * sizeof(struct input_event));
    }
}

static void emit_ev(int ufd, uint16_t type, uint16_t code, int32_t value) {
    struct input_event ev;
    memset(&ev, 0, sizeof(ev));
    ev.type = type;
    ev.code = code;
    ev.value = value;
    write_best_effort(ufd, &ev, sizeof(ev));
}

static int setup_telemetry_socket(void) {
    mkdir(RUN_DIR, 0755);
    chmod(RUN_DIR, 0755);
    unlink(SOCK_PATH);
    int sfd = socket(AF_UNIX, SOCK_STREAM | SOCK_NONBLOCK, 0);
    if (sfd < 0) return -1;
    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    snprintf(addr.sun_path, sizeof(addr.sun_path), "%s", SOCK_PATH);
    if (bind(sfd, (struct sockaddr *)&addr, sizeof(addr)) < 0 || listen(sfd, 16) < 0) {
        close(sfd);
        return -1;
    }
    chmod(SOCK_PATH, 0666);
    return sfd;
}

static bool is_mt_slot_attr(uint16_t code) {
    return code >= ABS_MT_TOUCH_MAJOR && code <= ABS_MT_TOOL_Y;
}

int main(int argc, char **argv) {
    (void)argc; (void)argv;
    signal(SIGTERM, on_sigterm);
    signal(SIGINT, on_sigterm);
    signal(SIGHUP, on_sighup);
    signal(SIGUSR1, on_sigusr1);
    signal(SIGPIPE, SIG_IGN);

    struct force_config cfg;
    config_load(&cfg, CONFIG_PATH);

    char ev_path[PATH_MAX], hid_path[PATH_MAX];
    int ev_fd = find_physical_trackpad(ev_path, sizeof(ev_path));
    if (ev_fd < 0) {
        fprintf(stderr, "aurora-force-touchd: Apple SPI Trackpad evdev not found\n");
        return 1;
    }
    int hid_fd = find_actuator_hidraw(hid_path, sizeof(hid_path));
    if (hid_fd < 0) {
        fprintf(stderr, "aurora-force-touchd: Apple SPI Actuator hidraw not found\n");
        close(ev_fd);
        return 1;
    }

    int res_x = 99, res_y = 98;
    int ui_fd = create_virtual_touchpad(ev_fd, &res_x, &res_y);
    if (ui_fd < 0) {
        perror("aurora-force-touchd: create_virtual_touchpad");
        close(hid_fd); close(ev_fd);
        return 1;
    }
    int deep_fd = create_virtual_deep_device();

    usleep(180000);

    if (ioctl(ev_fd, EVIOCGRAB, 1) < 0) {
        perror("aurora-force-touchd: EVIOCGRAB");
        if (deep_fd >= 0) close(deep_fd);
        close(ui_fd); close(hid_fd); close(ev_fd);
        return 1;
    }

    if (set_actuator_host_mode(hid_fd, true) < 0) {
        perror("aurora-force-touchd: SET 0x21=1");
        ioctl(ev_fd, EVIOCGRAB, 0);
        if (deep_fd >= 0) close(deep_fd);
        close(ui_fd); close(hid_fd); close(ev_fd);
        return 1;
    }

    g_hq.hid_fd = hid_fd;
    pthread_t htid;
    if (pthread_create(&htid, NULL, haptic_worker, NULL) != 0) {
        (void)set_actuator_host_mode(hid_fd, false);
        ioctl(ev_fd, EVIOCGRAB, 0);
        if (deep_fd >= 0) close(deep_fd);
        close(ui_fd); close(hid_fd); close(ev_fd);
        return 1;
    }

    int srv_fd = setup_telemetry_socket();
    int clients[MAX_CLIENTS];
    for (int i = 0; i < MAX_CLIENTS; i++) clients[i] = -1;
    int next_recycle = 0;

    struct slot_state slots[MAX_SLOTS];
    memset(slots, 0, sizeof(slots));
    for (int i = 0; i < MAX_SLOTS; i++) slots[i].tracking_id = -1;
    int cur_slot = 0;
    int ui_cur_slot = 0;
    resync_slots_from_kernel(ev_fd, slots, &cur_slot);
    sync_active_slots_to_uinput(ui_fd, slots, &ui_cur_slot);

    struct force_engine fe;
    memset(&fe, 0, sizeof(fe));

    struct input_event frame[MAX_FRAME_EVENTS];
    int nframe = 0;
    uint64_t last_telem_ns = 0;
    uint64_t last_syn_out_ns = 0;

    fprintf(stderr, "aurora-force-touchd: active on %s -> uinput, actuator %s (res %dx%d)\n",
            ev_path, hid_path, res_x, res_y);

    while (g_running) {
        if (g_reload) {
            g_reload = 0;
            config_load(&cfg, CONFIG_PATH);
        }
        if (g_reassert_mode) {
            g_reassert_mode = 0;
            pthread_mutex_lock(&g_hq.mu);
            g_hq.reassert = true;
            pthread_cond_signal(&g_hq.cv);
            pthread_mutex_unlock(&g_hq.mu);
        }

        struct pollfd pfds[2] = {
            { .fd = ev_fd, .events = POLLIN },
            { .fd = srv_fd >= 0 ? srv_fd : -1, .events = POLLIN },
        };
        int nfds = srv_fd >= 0 ? 2 : 1;
        int pr = poll(pfds, (nfds_t)nfds, 250);
        if (pr < 0) {
            if (errno == EINTR) continue;
            break;
        }

        if (srv_fd >= 0 && (pfds[1].revents & POLLIN)) {
            int cfd = accept4(srv_fd, NULL, NULL, SOCK_NONBLOCK);
            if (cfd >= 0) {
                bool placed = false;
                for (int i = 0; i < MAX_CLIENTS; i++) {
                    if (clients[i] < 0) { clients[i] = cfd; placed = true; break; }
                }
                if (!placed) {
                    close(clients[next_recycle]);
                    clients[next_recycle] = cfd;
                    next_recycle = (next_recycle + 1) % MAX_CLIENTS;
                }
                /* Immediate initial snapshot */
                char init_j[256];
                int ilen = snprintf(init_j, sizeof(init_j),
                    "{\"raw\":0,\"filt\":%d,\"thr\":%d,\"rel\":%d,\"deep_thr\":%d,\"fingers\":%d,\"major\":0,\"speed\":0,\"btn\":%d,\"deep\":%d,\"palm\":0}\n",
                    (int)lrint(fe.filt_max), (int)lrint(cfg.press_threshold),
                    (int)lrint(cfg.release_threshold), (int)lrint(cfg.deep_threshold),
                    fe.prev_active_count, fe.button_down ? 1 : 0, fe.deep_down ? 1 : 0);
                (void)send(cfd, init_j, (size_t)ilen, MSG_DONTWAIT | MSG_NOSIGNAL);
            }
        }

        if (!(pfds[0].revents & POLLIN)) continue;

        struct input_event evbuf[64];
        ssize_t rd = read(ev_fd, evbuf, sizeof(evbuf));
        if (rd <= 0) {
            if (rd < 0 && (errno == EAGAIN || errno == EINTR)) continue;
            break;
        }
        int nev = (int)(rd / (ssize_t)sizeof(struct input_event));
        for (int i = 0; i < nev; i++) {
            struct input_event *ev = &evbuf[i];
            if (ev->type == EV_SYN && ev->code == SYN_DROPPED) {
                nframe = 0;
                resync_slots_from_kernel(ev_fd, slots, &cur_slot);
                sync_active_slots_to_uinput(ui_fd, slots, &ui_cur_slot);
                continue;
            }
            if (ev->type == EV_ABS) {
                if (ev->code == ABS_MT_SLOT) {
                    cur_slot = clamp_int(ev->value, 0, MAX_SLOTS - 1);
                    ui_cur_slot = cur_slot;
                } else {
                    if (is_mt_slot_attr(ev->code) && ui_cur_slot != cur_slot) {
                        append_ev(frame, &nframe, MAX_FRAME_EVENTS - 4, EV_ABS, ABS_MT_SLOT, cur_slot);
                        ui_cur_slot = cur_slot;
                    }
                    switch (ev->code) {
                        case ABS_MT_TRACKING_ID:
                            slots[cur_slot].tracking_id = ev->value;
                            if (ev->value < 0) {
                                slots[cur_slot].known = false;
                                slots[cur_slot].pressure = 0;
                            }
                            break;
                        case ABS_MT_POSITION_X: slots[cur_slot].x = ev->value; break;
                        case ABS_MT_POSITION_Y: slots[cur_slot].y = ev->value; break;
                        case ABS_MT_PRESSURE: slots[cur_slot].pressure = ev->value; break;
                        case ABS_MT_TOUCH_MAJOR: slots[cur_slot].major = ev->value; break;
                        case ABS_MT_TOUCH_MINOR: slots[cur_slot].minor = ev->value; break;
                        case ABS_MT_TOOL_TYPE: slots[cur_slot].tool_type = ev->value; break;
                    }
                }
            }

            if (ev->type != EV_SYN) {
                if (ev->type == EV_KEY && ev->code == BTN_LEFT)
                    continue; /* Host synthesizes BTN_LEFT cleanly */
                if (nframe < MAX_FRAME_EVENTS - 4) {
                    frame[nframe] = *ev;
                    frame[nframe].time.tv_sec = 0;
                    frame[nframe].time.tv_usec = 0;
                    nframe++;
                }
                continue;
            }

            if (ev->code != SYN_REPORT) continue;

            uint64_t t_ns = now_ns();
            /* Prevent sub-2ms burst frames from tripping libinput tp_detect_jumps */
            if (last_syn_out_ns > 0 && t_ns > last_syn_out_ns && (t_ns - last_syn_out_ns) < 2500000ULL) {
                usleep((useconds_t)((2500000ULL - (t_ns - last_syn_out_ns)) / 1000ULL));
                t_ns = now_ns();
            }

            double dt_s = 0.0;
            bool valid_dt = fe.last_frame_ns > 0 && t_ns > fe.last_frame_ns &&
                            (t_ns - fe.last_frame_ns) <= 100000000ULL;
            if (valid_dt) dt_s = (double)(t_ns - fe.last_frame_ns) / 1e9;
            fe.last_frame_ns = t_ns;

            int active = 0, palm_blocked = 0, max_major = 0;
            int32_t max_p = 0, second_p = 0;

            for (int s = 0; s < MAX_SLOTS; s++) {
                if (slots[s].tracking_id < 0) continue;
                int mj = slots[s].major > slots[s].minor ? slots[s].major : slots[s].minor;
                if (mj > max_major) max_major = mj;
                bool is_palm = cfg.palm_filter &&
                    (slots[s].tool_type == MT_TOOL_PALM || mj > cfg.palm_major_max);
                if (is_palm) {
                    palm_blocked++;
                    continue;
                }
                active++;
                int32_t p = slots[s].pressure > 0 ? slots[s].pressure : 0;
                if (p >= max_p) { second_p = max_p; max_p = p; }
                else if (p > second_p) { second_p = p; }
            }

            bool entering_multi = fe.prev_active_count < 2 && active >= 2 && t_ns >= fe.gesture_hold_until_ns;
            bool leaving_multi = fe.prev_active_count >= 2 && active < 2;
            bool reanchor = entering_multi || leaving_multi;
            if (reanchor) {
                fe.single_boost = 0.0;
                fe.single_peak_boost = 0.0;
                fe.single_decay_start_ns = 0;
            }
            if (leaving_multi) {
                fe.gesture_boost = 0.0;
                fe.gesture_hold_until_ns = 0;
            }

            double max_speed = 0.0, max_raw_speed = 0.0, stat_p = 0.0;
            int moving_gesture = 0;
            for (int s = 0; s < MAX_SLOTS; s++) {
                if (slots[s].tracking_id < 0) continue;
                int mj = slots[s].major > slots[s].minor ? slots[s].major : slots[s].minor;
                if (cfg.palm_filter && (slots[s].tool_type == MT_TOOL_PALM || mj > cfg.palm_major_max))
                    continue;

                if (!slots[s].known || reanchor) {
                    slots[s].origin_x = slots[s].x;
                    slots[s].origin_y = slots[s].y;
                    slots[s].prev_x = slots[s].x;
                    slots[s].prev_y = slots[s].y;
                }
                double sp = 0.0, trav = 0.0;
                if (slots[s].known && valid_dt && dt_s > 0.0) {
                    double dx = delta_mm(slots[s].x, slots[s].prev_x, res_x);
                    double dy = delta_mm(slots[s].y, slots[s].prev_y, res_y);
                    sp = hypot(dx, dy) / dt_s;
                }
                if (slots[s].known && !reanchor) {
                    double tx = delta_mm(slots[s].x, slots[s].origin_x, res_x);
                    double ty = delta_mm(slots[s].y, slots[s].origin_y, res_y);
                    trav = hypot(tx, ty);
                }
                slots[s].prev_x = slots[s].x;
                slots[s].prev_y = slots[s].y;
                slots[s].known = true;

                if (sp > max_raw_speed) max_raw_speed = sp;
                if (trav >= 2.0 && sp > max_speed) max_speed = sp;
                if (trav >= 2.5 && sp >= 8.0) moving_gesture++;
                if (sp < 15.0 && trav < 2.5 && slots[s].pressure > stat_p)
                    stat_p = (double)slots[s].pressure;
            }
            fe.prev_active_count = active;
            fe.last_speed_mm_s = (int)lrint(max_raw_speed);

            if (!active) {
                fe.filt_max = 0.0;
                fe.filt_top2 = 0.0;
                fe.press_boost = 0.0;
                fe.single_boost = 0.0;
                fe.gesture_boost = 0.0;
                fe.stationary_pressure = 0.0;
            } else {
                double top2 = (double)max_p + (double)second_p;
                double a = cfg.filter_alpha;
                fe.filt_max = (1.0 - a) * fe.filt_max + a * (double)max_p;
                fe.filt_top2 = (1.0 - a) * fe.filt_top2 + a * top2;

                double cnt_boost = active >= 3 ? fmin((double)(active - 2) * 0.5, 2.0) : 0.0;
                double target_single = 0.0;
                if (max_speed > 15.0) {
                    double spc = fmin(max_speed, 100.0);
                    target_single = (spc - 15.0) / 85.0 * 1.5;
                }
                if (target_single >= fe.single_boost) {
                    fe.single_boost = target_single;
                    fe.single_peak_boost = target_single;
                    fe.single_decay_start_ns = 0;
                } else if (fe.single_boost > 0.0) {
                    if (!fe.single_decay_start_ns) {
                        fe.single_decay_start_ns = t_ns;
                        fe.single_peak_boost = fe.single_boost;
                    }
                    double el_ms = (double)(t_ns - fe.single_decay_start_ns) / 1e6;
                    double dec = el_ms >= 50.0 ? 0.0 : fe.single_peak_boost * (50.0 - el_ms) / 50.0;
                    if (target_single >= dec) {
                        fe.single_boost = target_single;
                        fe.single_peak_boost = target_single;
                        fe.single_decay_start_ns = 0;
                    } else {
                        fe.single_boost = dec;
                    }
                }
                if (moving_gesture >= 2) {
                    double gb = fmin(2.5 + (double)(moving_gesture - 2) * 0.5, 4.0);
                    if (gb > fe.gesture_boost) fe.gesture_boost = gb;
                    fe.gesture_hold_until_ns = t_ns + 150000000ULL;
                } else if (active < 2 || t_ns >= fe.gesture_hold_until_ns) {
                    fe.gesture_boost = 0.0;
                    fe.gesture_hold_until_ns = 0;
                }
                double pb = fmax(cnt_boost, fmax(fe.single_boost, fe.gesture_boost));
                fe.press_boost = cfg.motion_suppression ? pb * cfg.motion_boost_scale : 0.0;
                fe.stationary_pressure = (fe.gesture_boost <= 0.0 && active <= 2) ? stat_p : 0.0;
            }

            double eff_press_thr = cfg.press_threshold * (1.0 + fe.press_boost);
            if (cfg.motion_suppression && fe.stationary_pressure >= cfg.press_threshold && fe.gesture_boost <= 0.0)
                eff_press_thr = cfg.press_threshold;

            double col_thr = fmax(eff_press_thr * ((double)cfg.collective_num / (double)cfg.collective_den),
                                  2.0 * cfg.release_threshold + 1.0);
            double col_rel = fmin(cfg.release_threshold * ((double)cfg.collective_num / (double)cfg.collective_den),
                                  col_thr - 1.0);

            bool prev_btn = fe.button_down;
            bool cooldown_ok = (fe.last_release_ns == 0) ||
                               ((t_ns - fe.last_release_ns) >= (uint64_t)cfg.cooldown_ms * 1000000ULL);

            if (!fe.button_down) {
                if (active > 0 && cooldown_ok) {
                    double top2 = (double)max_p + (double)second_p;
                    if (fe.filt_max >= eff_press_thr && (double)max_p >= eff_press_thr) {
                        fe.button_down = true;
                        fe.collective = false;
                        fe.last_detent_idx = 0;
                        engine_reanchor(&fe, slots);
                        play_press(&cfg);
                    } else if (active >= 2 && fe.filt_top2 >= col_thr && top2 >= col_thr) {
                        fe.button_down = true;
                        fe.collective = true;
                        fe.last_detent_idx = 0;
                        engine_reanchor(&fe, slots);
                        play_press(&cfg);
                    }
                }
            } else {
                if (fe.filt_max <= cfg.release_threshold && (!fe.collective || fe.filt_top2 <= col_rel)) {
                    if (fe.deep_down) {
                        fe.deep_down = false;
                        if (deep_fd >= 0 && cfg.deep_emit_key) {
                            emit_ev(deep_fd, EV_KEY, KEY_FORCE_CLICK, 0);
                            emit_ev(deep_fd, EV_SYN, SYN_REPORT, 0);
                        }
                    }
                    fe.button_down = false;
                    fe.collective = false;
                    fe.last_release_ns = t_ns;
                    fe.last_detent_idx = 0;
                    engine_reanchor(&fe, slots);
                    play_release(&cfg);
                } else if (!fe.collective) {
                    if (cfg.deep_enabled) {
                        if (!fe.deep_down && fe.filt_max >= cfg.deep_threshold) {
                            fe.deep_down = true;
                            play_deep(&cfg);
                            if (deep_fd >= 0 && cfg.deep_emit_key) {
                                emit_ev(deep_fd, EV_KEY, KEY_FORCE_CLICK, 1);
                                emit_ev(deep_fd, EV_SYN, SYN_REPORT, 0);
                            }
                        } else if (fe.deep_down && fe.filt_max <= cfg.deep_release_threshold) {
                            fe.deep_down = false;
                            play_release(&cfg);
                            if (deep_fd >= 0 && cfg.deep_emit_key) {
                                emit_ev(deep_fd, EV_KEY, KEY_FORCE_CLICK, 0);
                                emit_ev(deep_fd, EV_SYN, SYN_REPORT, 0);
                            }
                        }
                    }
                    if (cfg.detents_enabled && fe.filt_max > eff_press_thr + 40.0) {
                        int idx = (int)((fe.filt_max - (eff_press_thr + 40.0)) / cfg.detent_step);
                        if (idx > fe.last_detent_idx) {
                            fe.last_detent_idx = idx;
                            play_detent(&cfg);
                        } else if (idx + 1 < fe.last_detent_idx) {
                            fe.last_detent_idx = idx + 1;
                        }
                    }
                }
            }

            if (fe.button_down != prev_btn)
                append_ev(frame, &nframe, MAX_FRAME_EVENTS, EV_KEY, BTN_LEFT, fe.button_down ? 1 : 0);
            append_ev(frame, &nframe, MAX_FRAME_EVENTS, EV_SYN, SYN_REPORT, 0);
            if (nframe > 0)
                write_best_effort(ui_fd, frame, (size_t)nframe * sizeof(struct input_event));
            last_syn_out_ns = t_ns;
            nframe = 0;

            if (srv_fd >= 0 && (t_ns - last_telem_ns >= 30000000ULL || fe.button_down != prev_btn)) {
                bool any_client = false;
                for (int k = 0; k < MAX_CLIENTS; k++) if (clients[k] >= 0) any_client = true;
                if (any_client) {
                    last_telem_ns = t_ns;
                    char jbuf[256];
                    int jlen = snprintf(jbuf, sizeof(jbuf),
                        "{\"raw\":%d,\"filt\":%d,\"thr\":%d,\"rel\":%d,\"deep_thr\":%d,\"fingers\":%d,\"major\":%d,\"speed\":%d,\"btn\":%d,\"deep\":%d,\"palm\":%d}\n",
                        max_p, (int)lrint(fe.filt_max), (int)lrint(eff_press_thr),
                        (int)lrint(cfg.release_threshold), (int)lrint(cfg.deep_threshold),
                        active, max_major, fe.last_speed_mm_s,
                        fe.button_down ? 1 : 0, fe.deep_down ? 1 : 0, palm_blocked);
                    for (int k = 0; k < MAX_CLIENTS; k++) {
                        if (clients[k] < 0) continue;
                        ssize_t w = send(clients[k], jbuf, (size_t)jlen, MSG_DONTWAIT | MSG_NOSIGNAL);
                        if (w < 0 && errno != EAGAIN && errno != EWOULDBLOCK) {
                            close(clients[k]);
                            clients[k] = -1;
                        }
                    }
                }
            }
        }
    }

    pthread_mutex_lock(&g_hq.mu);
    g_hq.stop = true;
    pthread_cond_signal(&g_hq.cv);
    pthread_mutex_unlock(&g_hq.mu);
    pthread_join(htid, NULL);

    (void)set_actuator_host_mode(hid_fd, false);
    ioctl(ev_fd, EVIOCGRAB, 0);
    for (int k = 0; k < MAX_CLIENTS; k++) if (clients[k] >= 0) close(clients[k]);
    if (srv_fd >= 0) { close(srv_fd); unlink(SOCK_PATH); }
    if (deep_fd >= 0) { ioctl(deep_fd, UI_DEV_DESTROY); close(deep_fd); }
    ioctl(ui_fd, UI_DEV_DESTROY);
    close(ui_fd);
    close(hid_fd);
    close(ev_fd);
    return 0;
}
