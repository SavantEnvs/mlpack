// mlpack::Load() of a gzip-compressed CSV (DecompressGzipIfNeeded via zlib, then the CSV loader).
#define MLPACK_USE_ZLIB
#include "fuzz_common.hpp"

#include <filesystem>

// DecompressGzipIfNeeded() inflates into std::filesystem::temp_directory_path() and never removes
// the result, so point $TMPDIR at a private directory and empty it after every input.
static std::string scratch;

extern "C" int LLVMFuzzerInitialize(int*, char***)
{
  fuzz::fuzz_init();
  const char* dir = getenv("TMPDIR");
  std::string tmpl = std::string(dir && *dir ? dir : "/tmp") + "/mlpack_gz_XXXXXX";
  std::vector<char> buf(tmpl.begin(), tmpl.end());
  buf.push_back('\0');
  if (mkdtemp(buf.data()) != nullptr)
  {
    scratch = buf.data();
    setenv("TMPDIR", scratch.c_str(), 1);
  }
  return 0;
}

static void ClearScratch()
{
  if (scratch.empty())
    return;
  std::error_code ec;
  for (const auto& e : std::filesystem::directory_iterator(scratch, ec))
    std::filesystem::remove_all(e.path(), ec);
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
  fuzz::TempFile f(data, size, ".csv.gz");
  if (!f.ok)
    return 0;
  mlpack::TextOptions opts;
  opts.Fatal() = false;
  try
  {
    arma::mat m;
    mlpack::Load(f.path, m, opts);
  }
  catch (const std::exception&) { }
  ClearScratch();
  return 0;
}
