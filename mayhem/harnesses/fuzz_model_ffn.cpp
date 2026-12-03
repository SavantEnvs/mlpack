// mlpack::Load() of a serialized neural network (FFN<>): cereal polymorphic layer
// deserialization (JSON or binary archive, byte 0 picks), then a forward pass over a fixed input
// sized from the loaded network's own input dimensions.
// Polymorphic layer serialization is opt-in upstream; enable it like a model-loading program must.
#define MLPACK_ENABLE_ANN_SERIALIZATION
#include "fuzz_common.hpp"
#include <mlpack/methods/ann.hpp>

extern "C" int LLVMFuzzerInitialize(int*, char***) { fuzz::fuzz_init(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
  if (size < 1)
    return -1;
  const uint8_t sel = data[0];
  fuzz::TempFile f(data + 1, size - 1, (sel & 1) ? ".bin" : ".json");
  if (!f.ok)
    return 0;
  try
  {
    mlpack::FFN<> net;
    if (mlpack::Load(f.path, net, mlpack::NoFatal) && (sel & 2))
    {
      size_t in = 1;
      for (size_t d : net.InputDimensions())
        in *= d;
      if (in > 0 && in <= 4096)
      {
        arma::mat x(in, 2, arma::fill::ones), y;
        net.Predict(x, y);
      }
    }
  }
  catch (const std::exception&) { }
  return 0;
}
