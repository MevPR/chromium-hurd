// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// GNU/Hurd: keep fork() from copying glibc's user id lock while it is held.
//
// glibc's Hurd port protects its cached user and group ids with
// _hurd_id.lock.  access(), getuid(), getgroups(), posix_spawn() and their
// relatives take it (access() even across RPCs to the auth server), but
// fork() does not: it is not one of the locks _Fork takes before copying
// the address space.  When the browser forks a child while another thread
// holds the lock, the child gets it locked, and its exec*() then waits for
// it forever (hurdexec.c takes it to pass the ids to the new program).  The
// child never becomes the GPU, network or renderer process it was meant to
// be, and the browser shows nothing.
//
// Until glibc takes the lock around fork itself, make sure no thread of
// this process is inside one of these functions while fork() runs: wrap
// them here (the executable's definitions take precedence over libc's, also
// for the shared libraries Chromium uses), and let a pthread_atfork prepare
// handler wait for the threads already inside them and hold new ones off.

#include "build/build_config.h"

#if BUILDFLAG(IS_HURD)

#include <dlfcn.h>
#include <grp.h>
#include <pthread.h>
#include <sched.h>
#include <spawn.h>
#include <sys/types.h>
#include <unistd.h>

#include <atomic>

namespace {

// Number of threads inside a wrapped function.
std::atomic<int> g_active{0};
// Number of fork()s being prepared or running; wrapped functions wait
// while it is not zero.
std::atomic<int> g_forking{0};

void Enter() {
  for (;;) {
    while (g_forking.load() != 0) {
      sched_yield();
    }
    g_active.fetch_add(1);
    if (g_forking.load() == 0) {
      return;
    }
    g_active.fetch_sub(1);
  }
}

void Leave() {
  g_active.fetch_sub(1);
}

void PrepareFork() {
  g_forking.fetch_add(1);
  while (g_active.load() != 0) {
    sched_yield();
  }
}

void AfterForkInParent() {
  g_forking.fetch_sub(1);
}

void AfterForkInChild() {
  // Only the forking thread exists in the child.
  g_forking.store(0);
  g_active.store(0);
}

__attribute__((constructor)) void RegisterForkHandlers() {
  pthread_atfork(PrepareFork, AfterForkInParent, AfterForkInChild);
}

template <typename T>
T Real(const char* name) {
  return reinterpret_cast<T>(dlsym(RTLD_NEXT, name));
}

class Guard {
 public:
  Guard() { Enter(); }
  ~Guard() { Leave(); }
  Guard(const Guard&) = delete;
  Guard& operator=(const Guard&) = delete;
};

}  // namespace

#define HURD_ID_WRAP(ret, name, params, args)                       \
  extern "C" __attribute__((visibility("default"))) ret name params { \
    static auto real = Real<ret(*) params>(#name);                  \
    Guard guard;                                                     \
    return real args;                                                \
  }

HURD_ID_WRAP(int, access, (const char* path, int mode), (path, mode))
HURD_ID_WRAP(int,
             faccessat,
             (int fd, const char* path, int mode, int flags),
             (fd, path, mode, flags))
HURD_ID_WRAP(int, euidaccess, (const char* path, int mode), (path, mode))
HURD_ID_WRAP(int, eaccess, (const char* path, int mode), (path, mode))
HURD_ID_WRAP(uid_t, getuid, (void), ())
HURD_ID_WRAP(uid_t, geteuid, (void), ())
HURD_ID_WRAP(gid_t, getgid, (void), ())
HURD_ID_WRAP(gid_t, getegid, (void), ())
HURD_ID_WRAP(int, getgroups, (int size, gid_t* list), (size, list))
HURD_ID_WRAP(int,
             getresuid,
             (uid_t * ruid, uid_t* euid, uid_t* suid),
             (ruid, euid, suid))
HURD_ID_WRAP(int,
             getresgid,
             (gid_t * rgid, gid_t* egid, gid_t* sgid),
             (rgid, egid, sgid))
HURD_ID_WRAP(int,
             posix_spawn,
             (pid_t * pid,
              const char* path,
              const posix_spawn_file_actions_t* actions,
              const posix_spawnattr_t* attr,
              char* const argv[],
              char* const envp[]),
             (pid, path, actions, attr, argv, envp))
HURD_ID_WRAP(int,
             posix_spawnp,
             (pid_t * pid,
              const char* file,
              const posix_spawn_file_actions_t* actions,
              const posix_spawnattr_t* attr,
              char* const argv[],
              char* const envp[]),
             (pid, file, actions, attr, argv, envp))

#endif  // BUILDFLAG(IS_HURD)
