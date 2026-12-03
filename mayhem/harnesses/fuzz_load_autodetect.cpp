// mlpack::Load() with format auto-detection (GuessFileType header sniffing + Armadillo
// arma_ascii / arma_binary / raw / PGM readers). Byte 0 picks extension and element type.
#include "fuzz_common.hpp"

extern "C" int LLVMFuzzerInitialize(int*, char***) { fuzz::fuzz_init(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
  if (size < 1)
    return -1;
  const uint8_t sel = data[0];
  static const char* exts[] = { ".bin", ".txt", ".pgm", ".ppm", ".csv", ".dat", "", ".arm" };
  fuzz::TempFile f(data + 1, size - 1, exts[sel & 7]);
  if (!f.ok)
    return 0;
  mlpack::DataOptions opts;
  opts.Fatal() = false;
  opts.Format() = mlpack::FileType::AutoDetect;
  try
  {
    if (sel & 8)
    {
      arma::Mat<size_t> m;
      mlpack::Load(f.path, m, opts);
    }
    else
    {
      arma::mat m;
      mlpack::Load(f.path, m, opts);
    }
  }
  catch (const std::exception&) { }
  return 0;
}
