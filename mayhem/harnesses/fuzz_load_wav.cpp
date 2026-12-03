// mlpack::Load() of a WAV file (LoadWAV + bundled dr_wav). Byte 0 picks the element type.
#include "fuzz_load_audio.hpp"
extern "C" int LLVMFuzzerInitialize(int*, char***) { fuzz::fuzz_init(); return 0; }
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{ return FuzzAudio(data, size, ".wav"); }
