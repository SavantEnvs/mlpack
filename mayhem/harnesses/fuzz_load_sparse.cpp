// mlpack::Load() into arma::sp_mat (LoadSparse: coord ASCII / CSV / arma binary).
#include "fuzz_common.hpp"

extern "C" int LLVMFuzzerInitialize(int*, char***) { fuzz::fuzz_init(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
  if (size < 1)
    return -1;
  const uint8_t sel = data[0];
  static const char* exts[] = { ".txt", ".csv", ".tsv", ".bin" };
  fuzz::TempFile f(data + 1, size - 1, exts[sel & 3]);
  if (!f.ok)
    return 0;
  mlpack::TextOptions opts;
  opts.Fatal() = false;
  opts.NoTranspose() = (sel >> 2) & 1;
  try
  {
    arma::sp_mat m;
    mlpack::Load(f.path, m, opts);
  }
  catch (const std::exception&) { }
  return 0;
}
