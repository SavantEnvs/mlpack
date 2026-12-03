// Shared body for the WAV / MP3 harnesses: mlpack::Load() with AudioOptions (bundled dr_libs).
#include "fuzz_common.hpp"

template<typename eT>
static void LoadAudio(const std::string& path)
{
  mlpack::AudioOptions opts;
  opts.Fatal() = false;
  arma::Mat<eT> m;
  mlpack::Load(path, m, opts);
}

static int FuzzAudio(const uint8_t* data, size_t size, const char* ext)
{
  if (size < 1)
    return -1;
  const uint8_t sel = data[0];
  fuzz::TempFile f(data + 1, size - 1, ext);
  if (!f.ok)
    return 0;
  try
  {
    switch (sel & 3)
    {
      case 0: LoadAudio<double>(f.path); break;
      case 1: LoadAudio<float>(f.path); break;
      case 2: LoadAudio<int16_t>(f.path); break;
      default: LoadAudio<uint8_t>(f.path); break;
    }
  }
  catch (const std::exception&) { }
  return 0;
}
