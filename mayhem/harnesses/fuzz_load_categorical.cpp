// mlpack::Load() of a categorical CSV (mlpack's own LoadCSV + DatasetMapper).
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
  opts.Categorical() = true;
  opts.HasHeaders() = sel & 1;
  opts.Semicolon() = (sel >> 1) & 1;
  opts.NoTranspose() = (sel >> 3) & 1;
  try
  {
    arma::mat m;
    if (mlpack::Load(f.path, m, opts))
    {
      // Map the loaded values back through the dataset mapper, as callers do.
      const mlpack::DatasetInfo& info = opts.DatasetInfo();
      for (size_t d = 0; d < info.Dimensionality() && d < m.n_rows; ++d)
        if (info.Type(d) == mlpack::Datatype::categorical && m.n_cols > 0)
          (void) info.UnmapString((size_t) m(d, 0), d);
    }
  }
  catch (const std::exception&) { }
  return 0;
}
