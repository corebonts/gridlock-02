#pragma once
// The program around all tools/test_*.cpp together: see tools/run_all_tests.sh, which writes the list of them.
// Whatever a test includes has to be included here first, outside of the namespace the test is put into.
#include "src/gridlock.cpp"
#define main gridlock_host_main
#include "linux/linux_main.cpp"
#undef main
#include <signal.h>
#include <sys/wait.h>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace all_tests {
struct Test {
  const char *name;
  int (*go)(const char *arg);
  int shards;  // more than 1: the test takes "2/4" as its argument and does that part of its work
};
inline int call(int (*f)(), const char *) { return f(); }
inline int call(int (*f)(int, char **), const char *arg) {
  std::string name = "test", a = arg;
  char *argv[] = {&name[0], a.empty() ? nullptr : &a[0], nullptr};
  return f(a.empty() ? 1 : 2, argv);
}
struct Job {
  const Test *test;
  std::string arg, name;
};
struct Run {
  Job job;
  pid_t pid;
  double since;
  std::string log;
  bool late;
};
inline double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
inline void tail(const std::string &path, size_t lines) {
  std::vector<std::string> l;
  if (FILE *f = fopen(path.c_str(), "r")) {
    char b[1024];
    while (fgets(b, sizeof b, f)) l.push_back(b);
    fclose(f);
  }
  for (size_t i = l.size() > lines ? l.size() - lines : 0; i < l.size(); i++) printf("    | %s", l[i].c_str());
  if (!l.empty() && l.back().back() != '\n') puts("");
}
inline int run(const Test *tests, size_t n, int argc, char **argv) {
  // Half the cores: several of the tests have threads of their own. Each uses a bit under 1 GB.
  size_t jobs = std::max(2u, std::thread::hardware_concurrency() / 2);
  std::vector<Job> todo;
  auto add = [&](const Test &t) {
    if (t.shards < 2) return todo.push_back({&t, "", t.name});
    for (int i = 1; i <= t.shards; i++)
      todo.push_back({&t, std::to_string(i) + "/" + std::to_string(t.shards), std::string(t.name) + "-" + std::to_string(i)});
  };
  for (int i = 1; i < argc; i++) {
    const std::string a = argv[i];
    if (a == "--list") {
      for (size_t k = 0; k < n; k++) puts(tests[k].name);
      return 0;
    }
    if (a == "-j" && i + 1 < argc) {
      jobs = (size_t)std::max(1, atoi(argv[++i]));
      continue;
    }
    size_t k = 0;
    while (k < n && a != tests[k].name && a != std::string("test_") + tests[k].name) k++;
    if (k == n) {
      printf("ERROR: no test named '%s' (see --list)\n", a.c_str());
      return 2;
    }
    add(tests[k]);
  }
  if (todo.empty())
    for (size_t k = 0; k < n; k++) add(tests[k]);
  // The long ones first, so that none is left running alone at the end.
  std::stable_sort(todo.begin(), todo.end(), [](const Job &a, const Job &b) { return a.test->shards > b.test->shards; });
  const char *limit = getenv("GAME_TEST_TIMEOUT");
  const double most = limit ? atof(limit) : 1800;
  mkdir("linux/build/tests/logs", 0755);  // the script starts this in the root of the repository
  std::vector<Run> live;
  std::vector<std::string> failed;
  const double t0 = now();
  for (size_t next = 0; next < todo.size() || !live.empty();) {
    while (next < todo.size() && live.size() < jobs) {
      const Job &t = todo[next++];
      Run r{t, 0, now(), std::string("linux/build/tests/logs/") + t.name + ".log", false};
      fflush(nullptr);
      r.pid = fork();
      if (r.pid < 0) {
        perror("fork");
        return 2;
      }
      if (!r.pid) {
        if (!freopen(r.log.c_str(), "w", stdout) || dup2(fileno(stdout), 2) < 0) _exit(2);
        setvbuf(stdout, nullptr, _IOLBF, 0);
        exit(t.test->go(t.arg.c_str()));
      }
      live.push_back(r);
    }
    usleep(20000);
    for (size_t i = 0; i < live.size();) {
      Run &r = live[i];
      int st = 0;
      if (waitpid(r.pid, &st, WNOHANG) != r.pid) {
        if (now() - r.since > most && !r.late) {
          r.late = true;
          kill(r.pid, SIGKILL);
        }
        i++;
        continue;
      }
      const bool ok = WIFEXITED(st) && !WEXITSTATUS(st);
      const std::string why = ok                ? ""
                              : r.late          ? "  (took too long)"
                              : WIFSIGNALED(st) ? std::string("  (") + strsignal(WTERMSIG(st)) + ")"
                                                : "  (exit " + std::to_string(WEXITSTATUS(st)) + ")";
      printf("%s  %-16s %6.1f s%s\n", ok ? "PASS" : "FAIL", r.job.name.c_str(), now() - r.since, why.c_str());
      if (!ok) {
        failed.push_back(r.job.name);
        tail(r.log, 12);
      }
      fflush(stdout);
      live.erase(live.begin() + (long)i);
    }
  }
  printf("%zu of %zu tests passed in %.0f s\n", todo.size() - failed.size(), todo.size(), now() - t0);
  return failed.empty() ? 0 : 1;
}
}  // namespace all_tests
