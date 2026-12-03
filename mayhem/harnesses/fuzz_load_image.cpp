// mlpack::Load() of an image (bundled stb_image decoders) into arma::Mat<unsigned char>.
// Byte 0 picks the extension (decoder) and optional post-load resize.
#include "fuzz_common.hpp"

extern "C" int LLVMFuzzerInitialize(int*, char***) { fuzz::fuzz_init(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
  if (size < 1)
    return -1;
  const uint8_t sel = data[0];
  static const char* exts[] = { ".png", ".jpg", ".bmp", ".gif",
                                ".tga", ".psd", ".pic", ".pnm" };
  fuzz::TempFile f(data + 1, size - 1, exts[sel & 7]);
  if (!f.ok)
    return 0;
  mlpack::ImageOptions opts;
  opts.Fatal() = false;
  try
  {
    arma::Mat<unsigned char> m;
    if (mlpack::Load(f.path, m, opts) && (sel & 8) && m.n_elem > 0 &&
        m.n_elem < (1u << 20))
    {
      arma::mat d = arma::conv_to<arma::mat>::from(m);
      mlpack::ResizeImages(d, opts, 8, 8);
    }
  }
  catch (const std::exception&) { }
  return 0;
}
