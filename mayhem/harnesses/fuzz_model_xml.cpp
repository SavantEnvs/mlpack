// mlpack::Load() of a serialized model, cereal xml archive.
#include "fuzz_model.hpp"
extern "C" int LLVMFuzzerInitialize(int*, char***) { fuzz::fuzz_init(); return 0; }
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{ return FuzzModel(data, size, ".xml"); }
