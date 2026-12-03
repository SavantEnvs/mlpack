// mlpack::Load() of numeric text matrices (CSV/TSV/TXT) into arma::mat.
// Byte 0 picks the TextOptions flags and the extension; the rest is the file.
#include "fuzz_common.hpp"

extern "C" int LLVMFuzzerInitialize(int*, char***) { fuzz::fuzz_init(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
  if (size < 1)
    return -1;
  const uint8_t sel = data[0];
  static const char* exts[] = { ".csv", ".tsv", ".txt", ".csv" };
  fuzz::TempFile f(data + 1, size - 1, exts[(sel >> 4) & 3]);
  if (!f.ok)
    return 0;
  mlpack::TextOptions opts;
  opts.Fatal() = false;
  opts.HasHeaders() = sel & 1;
  opts.Semicolon() = (sel >> 1) & 1;
  opts.MissingToNan() = (sel >> 2) & 1;
  opts.NoTranspose() = (sel >> 3) & 1;
  try
  {
    if (sel & 0x40)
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
