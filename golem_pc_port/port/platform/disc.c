/* The disc (port/include/port/platform.h): the user's own copy, read by sector as the drive reads it.

   An ISO 9660 image (.iso) is read as it is: its sector numbers are the disc's. An extracted disc (a
   folder holding SYSTEM.CNF, SLUS_200.15, ERDATA.BIN and so on) has no sector numbers, so each of its
   files is given a run of sectors of its own, in path order; the game only ever reads a file through
   the sector sceCdSearchFile gave it (ERDATA.BIN's chunks are indexed by its unnamed sector-offset/count
   TOC), so any layout works.

   Every file on the disc is listed with its first sector, so that the log can say what the game reads. */
#if !defined(_WIN32)
#define _FILE_OFFSET_BITS 64
#define _POSIX_C_SOURCE 200809L
#endif
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <windows.h>
/* the 32-bit stat fails on files over 2 GB, such as the disc image */
#define stat _stat64
#else
#include <dirent.h>
#include <pthread.h>
#endif

#include "port/host.h"
#include "port/platform.h"
#include "port/profile.h"
#include "port/settings.h"

#ifdef MICH_HAVE_LIBCHDR
#include "libchdr/chd.h"
#endif

typedef struct {
    char *path;       /* ISO 9660 path without the version: "\SLES_530.73", "\DATA\HAYA\HAYA.BIN" */
    char *host_path;  /* an extracted disc's file on the host, else NULL */
    uint32_t lsn;
    uint32_t size;
    int is_member;    /* reserved (0 for top-level disc files) */
} DiscFile;

static FILE *image;      /* an ISO image, or NULL for a folder/CHD */
#ifdef MICH_HAVE_LIBCHDR
static chd_file *chd_image;
static uint32_t chd_hunkbytes;
static uint32_t chd_unitbytes;
static uint32_t chd_frames_per_hunk;
static uint32_t chd_user_offset;
static uint64_t chd_total_frames;
static uint8_t *chd_hunk_buf;
static uint32_t chd_cached_hunk;
static int chd_has_cached;
#endif
static DiscFile *files;
static int file_count;
static int file_capacity;
static uint32_t disc_sectors; /* the sectors the disc has */
static uint32_t iso_sectors_end; /* end of original ISO sectors before mod overlay */
static char active_mod_dir[1024];
static int mod_file_count;

/* the extracted disc's file open last, kept open for the reads that follow */
static FILE *open_host_file;
static const DiscFile *open_host_entry;

static char *copy_string(const char *s) {
    size_t n = strlen(s) + 1;
    char *copy = malloc(n);

    if (copy == NULL) {
        PORT_FATAL("out of memory");
    }
    memcpy(copy, s, n);
    return copy;
}

static void add_file(const char *path, const char *host_path, uint32_t lsn, uint32_t size, int is_member) {
    DiscFile *f;

    if (file_count == file_capacity) {
        file_capacity = file_capacity ? file_capacity * 2 : 256;
        files = realloc(files, (size_t)file_capacity * sizeof(DiscFile));
        if (files == NULL) {
            PORT_FATAL("out of memory");
        }
    }
    f = &files[file_count++];
    f->path = copy_string(path);
    f->host_path = host_path ? copy_string(host_path) : NULL;
    f->lsn = lsn;
    f->size = size;
    f->is_member = is_member;
}

static int seek_image(uint64_t offset) {
#ifdef _WIN32
    return _fseeki64(image, (__int64)offset, SEEK_SET);
#else
    return fseeko(image, (off_t)offset, SEEK_SET);
#endif
}

static int read_image(uint32_t lsn, uint32_t sectors, void *buffer) {
    size_t bytes = (size_t)sectors * DISC_SECTOR_SIZE;
    size_t got;

    if (seek_image((uint64_t)lsn * DISC_SECTOR_SIZE) != 0) {
        return 0;
    }
    got = fread(buffer, 1, bytes, image);
    if (got < bytes) {
        memset((unsigned char *)buffer + got, 0, bytes - got);
    }
    return got > 0;
}

static uint32_t le32(const unsigned char *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

#ifdef MICH_HAVE_LIBCHDR
static int chd_parse_int_field(const char *meta, const char *key, uint64_t *out) {
    const char *p = strstr(meta, key);
    if (!p) return 0;
    p += strlen(key);
    char *end = NULL;
    unsigned long long val = strtoull(p, &end, 10);
    if (end == p) return 0;
    *out = (uint64_t)val;
    return 1;
}

static int chd_parse_str_field(const char *meta, const char *key, char *out, size_t out_sz) {
    const char *p = strstr(meta, key);
    if (!p) return 0;
    p += strlen(key);
    size_t i = 0;
    while (p[i] && p[i] != ' ' && p[i] != '\t' && p[i] != '\r' && p[i] != '\n' && i + 1 < out_sz) {
        out[i] = p[i];
        i++;
    }
    out[i] = '\0';
    return i > 0;
}

static int chd_check_pvd_magic(const uint8_t *sector, uint32_t unitbytes, uint32_t offset) {
    if (offset + DISC_SECTOR_SIZE > unitbytes) return 0;
    return sector[offset + 0] == 0x01 && memcmp(sector + offset + 1, "CD001", 5) == 0 && sector[offset + 6] == 0x01;
}

static int read_chd_sectors(uint32_t lsn, uint32_t sectors, void *buffer) {
    unsigned char *out = (unsigned char *)buffer;
    uint32_t i;

    if (chd_image == NULL || chd_hunk_buf == NULL || chd_frames_per_hunk == 0) {
        return 0;
    }
    for (i = 0; i < sectors; i++) {
        uint64_t lba = (uint64_t)lsn + i;
        if (lba >= chd_total_frames) {
            memset(out + (size_t)i * DISC_SECTOR_SIZE, 0, DISC_SECTOR_SIZE);
            continue;
        }
        uint32_t hunk_idx = (uint32_t)(lba / chd_frames_per_hunk);
        uint32_t frame_in_hunk = (uint32_t)(lba % chd_frames_per_hunk);
        if (!chd_has_cached || chd_cached_hunk != hunk_idx) {
            if (chd_read(chd_image, hunk_idx, chd_hunk_buf) != CHDERR_NONE) {
                memset(out + (size_t)i * DISC_SECTOR_SIZE, 0, DISC_SECTOR_SIZE);
                return i > 0;
            }
            chd_cached_hunk = hunk_idx;
            chd_has_cached = 1;
        }
        memcpy(out + (size_t)i * DISC_SECTOR_SIZE,
               chd_hunk_buf + (size_t)frame_in_hunk * chd_unitbytes + chd_user_offset,
               DISC_SECTOR_SIZE);
    }
    return 1;
}
#endif

static int read_disc_sectors(uint32_t lsn, uint32_t sectors, void *buffer) {
#ifdef MICH_HAVE_LIBCHDR
    if (chd_image != NULL) {
        return read_chd_sectors(lsn, sectors, buffer);
    }
#endif
    return read_image(lsn, sectors, buffer);
}

/* ---- An ISO 9660 image ------------------------------------------------------------------------ */
static void walk_iso_directory(const char *dir_path, uint32_t lsn, uint32_t size, int depth) {
    unsigned char *data;
    uint32_t sectors = (size + DISC_SECTOR_SIZE - 1) / DISC_SECTOR_SIZE;
    uint32_t offset = 0;

    if (depth > 8 || sectors == 0) {
        return;
    }
    data = malloc((size_t)sectors * DISC_SECTOR_SIZE);
    if (data == NULL || !read_disc_sectors(lsn, sectors, data)) {
        PORT_FATAL("cannot read the disc's directory at sector %u", lsn);
    }
    while (offset < size) {
        const unsigned char *record = data + offset;
        unsigned length = record[0];
        char name[256];
        char path[512];
        unsigned name_length;
        unsigned i;

        if (length == 0) {
            /* records do not cross a sector: the rest of this one is empty */
            offset = (offset / DISC_SECTOR_SIZE + 1) * DISC_SECTOR_SIZE;
            continue;
        }
        name_length = record[32];
        if (!(name_length == 1 && (record[33] == 0 || record[33] == 1))) {
            for (i = 0; i < name_length && i < sizeof(name) - 1; i++) {
                name[i] = (char)record[33 + i];
            }
            name[i] = 0;
            /* the version (";1") is not part of the name kept */
            if (strchr(name, ';')) {
                *strchr(name, ';') = 0;
            }
            snprintf(path, sizeof(path), "%s\\%s", dir_path, name);
            if (record[25] & 2) {
                walk_iso_directory(path, le32(record + 2), le32(record + 10), depth + 1);
            } else {
                add_file(path, NULL, le32(record + 2), le32(record + 10), 0);
            }
        }
        offset += length;
    }
    free(data);
}

static int ends_with_ci(const char *s, const char *suffix) {
    size_t ls = s ? strlen(s) : 0;
    size_t lsf = suffix ? strlen(suffix) : 0;
    size_t i;
    if (ls < lsf) return 0;
    for (i = 0; i < lsf; i++) {
        if (tolower((unsigned char)s[ls - lsf + i]) != tolower((unsigned char)suffix[i])) return 0;
    }
    return 1;
}

static int is_chd_file(const char *path) {
    FILE *f;
    char hdr[8];
    if (ends_with_ci(path, ".chd")) return 1;
    f = fopen(path, "rb");
    if (f == NULL) return 0;
    memset(hdr, 0, sizeof(hdr));
    if (fread(hdr, 1, 8, f) != 8) {
        fclose(f);
        return 0;
    }
    fclose(f);
    return memcmp(hdr, "MComprHD", 8) == 0;
}

#ifdef MICH_HAVE_LIBCHDR
static void open_chd(const char *path) {
    unsigned char pvd[DISC_SECTOR_SIZE];
    const unsigned char *root;
    const chd_header *hdr;
    char meta[512];
    char track_type[64];
    uint32_t meta_len = 0, meta_tag = 0;
    uint8_t meta_flags = 0;
    chd_error err = chd_open(path, CHD_OPEN_READ, NULL, &chd_image);

    if (err != CHDERR_NONE || chd_image == NULL) {
        PORT_FATAL("cannot open CHD disc %s (%s)", path, chd_error_string(err));
    }
    chd_set_cache_budget(chd_image, 16u * 1024u * 1024u);
    hdr = chd_get_header(chd_image);
    if (hdr == NULL || hdr->hunkbytes == 0 || hdr->unitbytes == 0 || (hdr->hunkbytes % hdr->unitbytes) != 0) {
        PORT_FATAL("%s has an invalid CHD layout", path);
    }
    chd_hunkbytes = hdr->hunkbytes;
    chd_unitbytes = hdr->unitbytes;
    chd_frames_per_hunk = hdr->hunkbytes / hdr->unitbytes;
    chd_total_frames = 0;
    chd_user_offset = 0;
    memset(track_type, 0, sizeof(track_type));

    if (chd_get_metadata(chd_image, CDROM_TRACK_METADATA2_TAG, 0, meta, sizeof(meta) - 1, &meta_len, &meta_tag, &meta_flags) == CHDERR_NONE ||
        chd_get_metadata(chd_image, CDROM_TRACK_METADATA_TAG, 0, meta, sizeof(meta) - 1, &meta_len, &meta_tag, &meta_flags) == CHDERR_NONE) {
        if (meta_len >= sizeof(meta)) meta_len = sizeof(meta) - 1;
        meta[meta_len] = '\0';
        chd_parse_str_field(meta, "TYPE:", track_type, sizeof(track_type));
        chd_parse_int_field(meta, "FRAMES:", &chd_total_frames);
        if (strcmp(track_type, "MODE1_RAW") == 0) chd_user_offset = 16;
        else if (strcmp(track_type, "MODE2_RAW") == 0) chd_user_offset = 24;
        else chd_user_offset = 0;
    } else if (chd_unitbytes == DISC_SECTOR_SIZE) {
        chd_total_frames = hdr->logicalbytes / DISC_SECTOR_SIZE;
        chd_user_offset = 0;
    } else {
        PORT_FATAL("%s has an unsupported CHD unit size (%u)", path, (unsigned)chd_unitbytes);
    }

    chd_hunk_buf = (uint8_t *)malloc(chd_hunkbytes);
    if (chd_hunk_buf == NULL) {
        PORT_FATAL("out of memory for CHD hunk buffer");
    }
    chd_has_cached = 0;

    {
        uint32_t hunk16 = 16u / chd_frames_per_hunk;
        uint32_t frame16 = 16u % chd_frames_per_hunk;
        if (chd_read(chd_image, hunk16, chd_hunk_buf) != CHDERR_NONE) {
            PORT_FATAL("%s: failed reading sector 16 from CHD", path);
        }
        chd_cached_hunk = hunk16;
        chd_has_cached = 1;
        const uint8_t *sec16 = chd_hunk_buf + (size_t)frame16 * chd_unitbytes;
        if (!chd_check_pvd_magic(sec16, chd_unitbytes, chd_user_offset)) {
            uint32_t cands[3] = {0u, 16u, 24u};
            int ok = 0;
            for (int k = 0; k < 3; k++) {
                if (chd_check_pvd_magic(sec16, chd_unitbytes, cands[k])) {
                    chd_user_offset = cands[k];
                    ok = 1;
                    break;
                }
            }
            if (!ok) {
                PORT_FATAL("%s is not an ISO 9660 CHD image", path);
            }
        }
        memcpy(pvd, sec16 + chd_user_offset, DISC_SECTOR_SIZE);
    }
    if (chd_total_frames == 0) {
        chd_total_frames = le32(pvd + 80);
    }
    disc_sectors = le32(pvd + 80);
    if (disc_sectors == 0 || (uint64_t)disc_sectors > chd_total_frames) {
        disc_sectors = (uint32_t)chd_total_frames;
    }
    root = pvd + 156;
    walk_iso_directory("", le32(root + 2), le32(root + 10), 0);
}
#endif

static void open_iso(const char *path) {
    unsigned char pvd[DISC_SECTOR_SIZE];
    const unsigned char *root;

    image = fopen(path, "rb");
    if (image == NULL) {
        PORT_FATAL("cannot open the disc image %s", path);
    }
    if (!read_image(16, 1, pvd) || pvd[0] != 1 || memcmp(pvd + 1, "CD001", 5) != 0) {
        PORT_FATAL("%s is not an ISO 9660 image", path);
    }
    disc_sectors = le32(pvd + 80);
    root = pvd + 156;
    walk_iso_directory("", le32(root + 2), le32(root + 10), 0);
}

/* ---- An extracted disc ------------------------------------------------------------------------ */
static uint32_t next_folder_lsn = 0x200;

static int compare_strings(const void *a, const void *b) {
    return strcmp(*(char *const *)a, *(char *const *)b);
}

static void upper(char *s) {
    for (; *s; s++) {
        *s = (char)toupper((unsigned char)*s);
    }
}

static void add_name(char ***names, int *n, int *capacity, const char *name) {
    if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0) {
        return;
    }
    if (*n == *capacity) {
        *capacity = *capacity ? *capacity * 2 : 32;
        *names = realloc(*names, (size_t)*capacity * sizeof(char *));
        if (*names == NULL) {
            PORT_FATAL("out of memory");
        }
    }
    (*names)[(*n)++] = copy_string(name);
}

/* the names in a host folder, sorted (so that the layout is the same on every host) */
static char **list_folder(const char *host_dir, int *count) {
    char **names = NULL;
    int n = 0, capacity = 0;
#ifdef _WIN32
    char pattern[1024];
    WIN32_FIND_DATAA found;
    HANDLE find;

    snprintf(pattern, sizeof(pattern), "%s\\*", host_dir);
    find = FindFirstFileA(pattern, &found);
    if (find != INVALID_HANDLE_VALUE) {
        do {
            add_name(&names, &n, &capacity, found.cFileName);
        } while (FindNextFileA(find, &found));
        FindClose(find);
    }
#else
    DIR *dir = opendir(host_dir);
    struct dirent *entry;

    if (dir != NULL) {
        while ((entry = readdir(dir)) != NULL) {
            add_name(&names, &n, &capacity, entry->d_name);
        }
        closedir(dir);
    }
#endif
    if (n > 0) {
        qsort(names, (size_t)n, sizeof(char *), compare_strings);
    }
    *count = n;
    return names;
}

static void walk_folder(const char *dir_path, const char *host_dir, int depth) {
    int count, i;
    char **names = list_folder(host_dir, &count);

    for (i = 0; i < count; i++) {
        char host_path[1024];
        char path[512];
        struct stat info;

        snprintf(host_path, sizeof(host_path), "%s/%s", host_dir, names[i]);
        snprintf(path, sizeof(path), "%s\\%s", dir_path, names[i]);
        upper(path);
        if (stat(host_path, &info) != 0) {
            /* gone since it was listed */
        } else if (S_ISDIR(info.st_mode)) {
            if (depth < 8) {
                walk_folder(path, host_path, depth + 1);
            }
        } else if ((uint64_t)info.st_size < 0xFFFFFFFFu) {
            uint32_t size = (uint32_t)info.st_size;

            add_file(path, host_path, next_folder_lsn, size, 0);
            next_folder_lsn += (size + DISC_SECTOR_SIZE - 1) / DISC_SECTOR_SIZE + 1;
        }
        free(names[i]);
    }
    free(names);
}

static int compare_lsn(const void *a, const void *b) {
    const DiscFile *x = a, *y = b;

    if (x->lsn != y->lsn) {
        return x->lsn < y->lsn ? -1 : 1;
    }
    return x->is_member - y->is_member;
}

static int same_path(const char *wanted, const char *listed);

static int is_dir_path(const char *p) {
    struct stat info;

    return p != NULL && *p != 0 && stat(p, &info) == 0 && S_ISDIR(info.st_mode);
}

static int resolve_mod_dir(char *out, size_t out_size) {
    const char *req = port_options.mod_dir;

    out[0] = 0;
    if (req != NULL && *req != 0) {
        if (strcmp(req, "none") == 0 || strcmp(req, "off") == 0) {
            return 0;
        }
        if (is_dir_path(req)) {
            snprintf(out, out_size, "%s", req);
            return 1;
        }
        {
            char probe[1024];

            snprintf(probe, sizeof(probe), "%s/%s", port_mods_dir(), req);
            if (is_dir_path(probe)) {
                snprintf(out, out_size, "%s", probe);
                return 1;
            }
        }
        fprintf(stderr, "[disc] warning: --mod \"%s\" not found under %s\n", req, port_mods_dir());
        return 0;
    }
    {
        const char *env = getenv("MICH_MOD_DIR");

        if (env == NULL || *env == 0) {
            env = getenv("PS2_MOD_DIR");
        }
        if (is_dir_path(env)) {
            snprintf(out, out_size, "%s", env);
            return 1;
        }
    }
    if (port_settings.active_mod[0] != 0) {
        char probe[1024];

        snprintf(probe, sizeof(probe), "%s/%s", port_mods_dir(), port_settings.active_mod);
        if (is_dir_path(probe)) {
            snprintf(out, out_size, "%s", probe);
            return 1;
        }
        fprintf(stderr, "[disc] warning: active_mod \"%s\" not found under %s\n",
                port_settings.active_mod, port_mods_dir());
    }
    return 0;
}

static int str_ieq(const char *a, const char *b) {
    for (; *a && *b; a++, b++) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) {
            return 0;
        }
    }
    return *a == 0 && *b == 0;
}

static int is_mod_metadata_file(const char *name) {
    return str_ieq(name, "README.txt") || str_ieq(name, "README.md") || str_ieq(name, "mod.json");
}

static void walk_mod_folder(const char *dir_path, const char *host_dir, int depth, uint32_t *next_lsn) {
    int count, i;
    char **names = list_folder(host_dir, &count);

    for (i = 0; i < count; i++) {
        char host_path[1024];
        char path[512];
        struct stat info;

        snprintf(host_path, sizeof(host_path), "%s/%s", host_dir, names[i]);
        snprintf(path, sizeof(path), "%s\\%s", dir_path, names[i]);
        upper(path);
        if (stat(host_path, &info) != 0) {
            /* gone since it was listed */
        } else if (S_ISDIR(info.st_mode)) {
            if (depth < 8) {
                walk_mod_folder(path, host_path, depth + 1, next_lsn);
            }
        } else if (depth == 0 && is_mod_metadata_file(names[i])) {
            /* skip mod pack documentation/manifest at root */
        } else if ((uint64_t)info.st_size < 0xFFFFFFFFu) {
            uint32_t size = (uint32_t)info.st_size;
            int found = -1;
            int j;

            for (j = 0; j < file_count; j++) {
                if (!files[j].is_member && same_path(path, files[j].path)) {
                    found = j;
                    break;
                }
            }
            if (found >= 0) {
                free(files[found].host_path);
                files[found].host_path = copy_string(host_path);
                files[found].size = size;
                files[found].lsn = *next_lsn;
            } else {
                add_file(path, host_path, *next_lsn, size, 0);
            }
            *next_lsn += (size + DISC_SECTOR_SIZE - 1) / DISC_SECTOR_SIZE + 1;
            mod_file_count++;
        }
        free(names[i]);
    }
    free(names);
}

void port_disc_open(const char *path) {
    struct stat info;

    if (path == NULL) {
        PORT_FATAL("no disc: drop your .chd/.iso into 'drop rom here', pass --disc <path> (or MICH_DISC), or launch via Golem");
    }
    if (stat(path, &info) != 0) {
        PORT_FATAL("the disc %s does not exist", path);
    }
    if (S_ISDIR(info.st_mode)) {
        walk_folder("", path, 0);
        disc_sectors = next_folder_lsn;
        iso_sectors_end = 0;
#ifdef MICH_HAVE_LIBCHDR
    } else if (is_chd_file(path)) {
        open_chd(path);
        iso_sectors_end = disc_sectors;
#endif
    } else {
        open_iso(path);
        iso_sectors_end = disc_sectors;
    }
    if (!port_disc_find("\\SYSTEM.CNF", NULL, NULL) || !port_disc_find("\\SLES_530.73", NULL, NULL) ||
        !port_disc_find("\\DATA\\HAYA\\HAYA.BIN", NULL, NULL)) {
        PORT_FATAL("%s is not Michigan - Report from Hell's disc (no SYSTEM.CNF, SLES_530.73 or DATA\\HAYA\\HAYA.BIN)", path);
    }
    active_mod_dir[0] = 0;
    mod_file_count = 0;
    if (resolve_mod_dir(active_mod_dir, sizeof(active_mod_dir))) {
        uint32_t mod_next_lsn = disc_sectors + 0x100u;

        walk_mod_folder("", active_mod_dir, 0, &mod_next_lsn);
        if (mod_file_count > 0) {
            disc_sectors = mod_next_lsn;
        }
        fprintf(stderr, "[disc] mod overlay: %s (%d files)\n", active_mod_dir, mod_file_count);
    }
    qsort(files, (size_t)file_count, sizeof(DiscFile), compare_lsn);
#ifdef MICH_HAVE_LIBCHDR
    fprintf(stderr, "[disc] %s: %s, %d files\n", path, chd_image ? "CHD image" : (image ? "ISO image" : "folder"), file_count);
#else
    fprintf(stderr, "[disc] %s: %s, %d files\n", path, image ? "ISO image" : "folder", file_count);
#endif
}

/* Compares an ISO 9660 path with a listed one: any case, '/' or '\', the version (";1") left out. */
static int same_path(const char *wanted, const char *listed) {
    if (*wanted != '\\' && *wanted != '/') {
        listed++; /* the listed paths start with '\' */
    }
    for (;; wanted++, listed++) {
        char a = *wanted == '/' ? '\\' : (char)toupper((unsigned char)*wanted);
        char b = (char)toupper((unsigned char)*listed);

        if (a == ';' || a == 0) {
            return b == 0;
        }
        if (a != b) {
            return 0;
        }
    }
}

int port_disc_find(const char *path, uint32_t *lsn, uint32_t *size) {
    int i;

    for (i = 0; i < file_count; i++) {
        if (!files[i].is_member && same_path(path, files[i].path)) {
            if (lsn) {
                *lsn = files[i].lsn;
            }
            if (size) {
                *size = files[i].size;
            }
            return 1;
        }
    }
    return 0;
}

/* The listed file (not a member) holding a sector, for an extracted disc. */
static const DiscFile *host_file_at(uint32_t lsn) {
    int i;

    for (i = 0; i < file_count; i++) {
        const DiscFile *f = &files[i];
        uint32_t sectors = (f->size + DISC_SECTOR_SIZE - 1) / DISC_SECTOR_SIZE;

        if (!f->is_member && lsn >= f->lsn && lsn < f->lsn + (sectors ? sectors : 1)) {
            return f;
        }
    }
    return NULL;
}

/* One reader at a time: the image is one FILE (a seek, then a read), and the sound driver reads its
   streams from the audio thread (port/audio) while the game reads from its own */
#ifdef _WIN32
static SRWLOCK read_lock = SRWLOCK_INIT;
#define READ_LOCK() AcquireSRWLockExclusive(&read_lock)
#define READ_UNLOCK() ReleaseSRWLockExclusive(&read_lock)
#else
static pthread_mutex_t read_lock = PTHREAD_MUTEX_INITIALIZER;
#define READ_LOCK() pthread_mutex_lock(&read_lock)
#define READ_UNLOCK() pthread_mutex_unlock(&read_lock)
#endif

static int disc_read(uint32_t lsn, uint32_t sectors, void *buffer);

double port_hitch_disc_ms; /* (KF4_HITCH_MS, measure) */
uint64_t port_hitch_disc_bytes;

int port_disc_read(uint32_t lsn, uint32_t sectors, void *buffer) {
    int result;
    double t0 = port_wall_seconds();

    READ_LOCK();
    result = disc_read(lsn, sectors, buffer);
    READ_UNLOCK();
    port_hitch_disc_ms += (port_wall_seconds() - t0) * 1e3;
    port_hitch_disc_bytes += (uint64_t)sectors * 2048;
    if (port_profile_on()) {
        port_profile_add(PROFILE_DISC, (uint64_t)((port_wall_seconds() - t0) * 1e9));
    }
    return result;
}

static int disc_read(uint32_t lsn, uint32_t sectors, void *buffer) {
    unsigned char *out = buffer;

    if (lsn >= disc_sectors) {
        return 0;
    }
#ifdef MICH_HAVE_LIBCHDR
    if ((image != NULL || chd_image != NULL) && lsn < iso_sectors_end) {
        return read_disc_sectors(lsn, sectors, buffer);
    }
#else
    if (image != NULL && lsn < iso_sectors_end) {
        return read_image(lsn, sectors, buffer);
    }
#endif
    /* an extracted disc: sector by run of one file */
    while (sectors > 0) {
        const DiscFile *f = host_file_at(lsn);
        uint32_t run;
        size_t want, got = 0;

        if (f == NULL) {
            memset(out, 0, DISC_SECTOR_SIZE);
            out += DISC_SECTOR_SIZE;
            lsn++;
            sectors--;
            continue;
        }
        run = (f->size + DISC_SECTOR_SIZE - 1) / DISC_SECTOR_SIZE - (lsn - f->lsn);
        if (run > sectors) {
            run = sectors;
        }
        if (run == 0) {
            run = 1;
        }
        want = (size_t)run * DISC_SECTOR_SIZE;
        if (open_host_entry != f) {
            if (open_host_file != NULL) {
                fclose(open_host_file);
            }
            open_host_file = fopen(f->host_path, "rb");
            open_host_entry = open_host_file ? f : NULL;
        }
        if (open_host_file != NULL) {
#ifdef _WIN32
            _fseeki64(open_host_file, (__int64)(lsn - f->lsn) * DISC_SECTOR_SIZE, SEEK_SET);
#else
            fseeko(open_host_file, (off_t)(lsn - f->lsn) * DISC_SECTOR_SIZE, SEEK_SET);
#endif
            got = fread(out, 1, want, open_host_file);
        }
        if (got < want) {
            memset(out + got, 0, want - got);
        }
        out += want;
        lsn += run;
        sectors -= run;
    }
    return 1;
}

const char *port_disc_name_at(uint32_t lsn, uint32_t *first_lsn) {
    int low = 0, high = file_count - 1, found = -1;

    /* the last listed entry that starts at or before lsn */
    while (low <= high) {
        int mid = (low + high) / 2;

        if (files[mid].lsn <= lsn) {
            found = mid;
            low = mid + 1;
        } else {
            high = mid - 1;
        }
    }
    if (found < 0) {
        return NULL;
    }
    if (first_lsn) {
        *first_lsn = files[found].lsn;
    }
    return files[found].path;
}

const char *port_disc_mod_dir(void) {
    return active_mod_dir;
}

int port_disc_mod_file_count(void) {
    return mod_file_count;
}
