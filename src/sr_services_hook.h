#ifndef SR_SERVICES_HOOK_H
#define SR_SERVICES_HOOK_H

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#define SR_SERVICES_SH_BODY                                                      \
  "#!/system/bin/sh\n"                                                           \
  "rm -f /dev/.ksu_services_ran\n"                                               \
  "(\n"                                                                          \
  "    i=0\n"                                                                    \
  "    while [ $i -lt 60 ]; do\n"                                                \
  "        [ -n \"$(pidof zygote64 2>/dev/null || pidof zygote 2>/dev/null)\" ] && break\n" \
  "        sleep 0.5\n"                                                          \
  "        i=$((i + 1))\n"                                                       \
  "    done\n"                                                                   \
  "    sleep 1\n"                                                                \
  "    if [ ! -f /dev/.ksu_services_ran ]; then\n"                               \
  "        touch /dev/.ksu_services_ran\n"                                       \
  "        BB=/data/adb/ksu/bin/busybox\n"                                       \
  "        [ -x \"$BB\" ] || BB=/system/bin/sh\n"                                \
  "        export KSU=true\n"                                                    \
  "        export KSU_VER=v3.2.5\n"                                              \
  "        export KSU_VER_CODE=33214\n"                                          \
  "        export ASH_STANDALONE=1\n"                                            \
  "        export PATH=\"/data/adb/ksu/bin:$PATH\"\n"                            \
  "        for s in /data/adb/service.d/*.sh; do\n"                              \
  "            [ -x \"$s\" ] && \"$BB\" sh \"$s\" &\n"                           \
  "        done\n"                                                               \
  "        META=$(readlink -f /data/adb/metamodule 2>/dev/null)\n"               \
  "        for m in /data/adb/modules/*; do\n"                                   \
  "            [ -d \"$m\" ] || continue\n"                                      \
  "            [ \"$m\" = \"$META\" ] && continue\n"                             \
  "            [ -f \"$m/disable\" ] || [ -f \"$m/remove\" ] && continue\n"      \
  "            [ -f \"$m/service.sh\" ] || continue\n"                           \
  "            (\n"                                                              \
  "                export KSU_MODULE=\"${m##*/}\"\n"                             \
  "                cd \"$m\" && \"$BB\" sh \"$m/service.sh\"\n"                  \
  "            ) &\n"                                                            \
  "        done\n"                                                               \
  "    fi\n"                                                                     \
  ") >/dev/null 2>&1 &\n"

#define MARK_SERVICES_SH_BODY                                                    \
  "#!/system/bin/sh\n"                                                           \
  "touch /dev/.ksu_services_ran\n"

static inline void sr_write_hook_file(const char *path, const char *content, size_t len) {
  int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0755);
  if (fd < 0) return;
  size_t off = 0;
  while (off < len) {
    ssize_t w = write(fd, content + off, len - off);
    if (w <= 0) break;
    off += (size_t)w;
  }
  fchmod(fd, 0755);
  close(fd);
}

static inline void install_sr_services_hook(void) {
  static const char sr_services_sh[] = SR_SERVICES_SH_BODY;
  static const char mark_services_sh[] = MARK_SERVICES_SH_BODY;

  mkdir("/data/adb", 0700);
  mkdir("/data/adb/post-fs-data.d", 0755);
  mkdir("/data/adb/service.d", 0755);

  sr_write_hook_file("/data/adb/post-fs-data.d/00_sr_services.sh",
                     sr_services_sh, sizeof(sr_services_sh) - 1);
  sr_write_hook_file("/data/adb/service.d/00_mark_services.sh",
                     mark_services_sh, sizeof(mark_services_sh) - 1);
}

#endif
