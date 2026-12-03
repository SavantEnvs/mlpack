// mlpack::Load() of an ARFF file (LoadARFF: @relation/@attribute/@data parser).
#include "fuzz_common.hpp"

extern "C" int LLVMFuzzerInitialize(int*, char***) { fuzz::fuzz_init(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
  fuzz::TempFile f(data, size, ".arff");
  if (!f.ok)
    return 0;
  mlpack::TextOptions opts;
  opts.Fatal() = false;
  opts.Categorical() = true;
  try
  {
    arma::mat m;
    mlpack::Load(f.path, m, opts);
  }
  catch (const std::exception&) { }
  return 0;
}
