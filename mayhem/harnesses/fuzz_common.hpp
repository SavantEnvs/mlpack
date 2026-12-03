// Shared helpers for the mlpack fuzz harnesses.
//
// mlpack::Load() only takes a file name and picks the parser from its extension, so every harness
// writes the fuzz input to a fresh per-input temp file (under $TMPDIR, default /tmp) with the right
// suffix, calls the public Load() API on it, and unlinks it. Nothing is kept across inputs except
// the logging switch set once in fuzz_init() (Warn/Info output silenced; read-only afterwards).
#ifndef MLPACK_MAYHEM_FUZZ_COMMON_HPP
#define MLPACK_MAYHEM_FUZZ_COMMON_HPP

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <unistd.h>

#include <mlpack/core.hpp>

namespace fuzz {

class TempFile
{
 public:
  TempFile(const uint8_t* data, size_t size, const std::string& suffix)
  {
    const char* dir = getenv("TMPDIR");
    if (dir == nullptr || *dir == '\0')
      dir = "/tmp";
    std::string tmpl = std::string(dir) + "/mlpack_fuzz_XXXXXX" + suffix;
    buf.assign(tmpl.begin(), tmpl.end());
    buf.push_back('\0');
    int fd = mkstemps(buf.data(), (int) suffix.size());
    if (fd < 0)
      return;
    size_t off = 0;
    while (off < size)
    {
      ssize_t n = write(fd, data + off, size - off);
      if (n <= 0)
        break;
      off += (size_t) n;
    }
    close(fd);
    ok = (off == size);
    path = buf.data();
  }
  ~TempFile() { if (!path.empty()) unlink(path.c_str()); }
  bool ok = false;
  std::string path;
 private:
  std::vector<char> buf;
};

inline void fuzz_init()
{
  mlpack::Log::Warn.ignoreInput = true;
  mlpack::Log::Info.ignoreInput = true;
}

} // namespace fuzz

#endif
