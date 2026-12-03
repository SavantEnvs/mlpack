// Shared body for the model-deserialization harnesses: mlpack::Load(file, model) through cereal
// (JSON / XML / binary archive, chosen by the file extension), then a round-trip Save() of the
// loaded object to exercise its serialize() on the deserialized state. Byte 0 picks the model.
#include "fuzz_common.hpp"
#include <mlpack/methods/decision_tree.hpp>
#include <mlpack/methods/random_forest.hpp>
#include <mlpack/methods/naive_bayes.hpp>
#include <mlpack/methods/gmm.hpp>
#include <mlpack/methods/hmm.hpp>
#include <mlpack/methods/linear_regression.hpp>
#include <mlpack/methods/logistic_regression.hpp>
#include <mlpack/methods/perceptron.hpp>


template<typename Model>
static void LoadModel(const std::string& path, const char* ext)
{
  Model model;
  if (mlpack::Load(path, model, mlpack::NoFatal))
  {
    fuzz::TempFile out(nullptr, 0, ext);
    if (out.ok)
      mlpack::Save(out.path, model, mlpack::NoFatal);
  }
}

static int FuzzModel(const uint8_t* data, size_t size, const char* ext)
{
  if (size < 1)
    return -1;
  const uint8_t sel = data[0];
  fuzz::TempFile f(data + 1, size - 1, ext);
  if (!f.ok)
    return 0;
  try
  {
    switch (sel & 7)
    {
      case 0: LoadModel<mlpack::DecisionTree<>>(f.path, ext); break;
      case 1: LoadModel<mlpack::RandomForest<>>(f.path, ext); break;
      case 2: LoadModel<mlpack::NaiveBayesClassifier<>>(f.path, ext); break;
      case 3: LoadModel<mlpack::GMM>(f.path, ext); break;
      case 4: LoadModel<mlpack::HMM<mlpack::DiscreteDistribution<>>>(f.path, ext); break;
      case 5: LoadModel<mlpack::LinearRegression<>>(f.path, ext); break;
      case 6: LoadModel<mlpack::LogisticRegression<>>(f.path, ext); break;
      default: LoadModel<mlpack::Perceptron<>>(f.path, ext); break;
    }
  }
  catch (const std::exception&) { }
  return 0;
}
