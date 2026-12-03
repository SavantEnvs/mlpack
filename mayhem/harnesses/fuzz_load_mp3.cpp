// mlpack::Load() of an MP3 file (LoadMP3 + bundled dr_mp3). Byte 0 picks the element type.
#include "fuzz_load_audio.hpp"
extern "C" int LLVMFuzzerInitialize(int*, char***) { fuzz::fuzz_init(); return 0; }
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{ return FuzzAudio(data, size, ".mp3"); }
