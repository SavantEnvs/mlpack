// StringEncoding over fuzz text: DictionaryEncoding / BagOfWordsEncoding / TfIdfEncoding with the
// SplitByAnyOf or CharExtract tokenizer. Input lines are the documents; byte 0 picks the policy,
// the tokenizer and the output type.
#include "fuzz_common.hpp"

extern "C" int LLVMFuzzerInitialize(int*, char***) { fuzz::fuzz_init(); return 0; }

template<typename Encoder, typename Tokenizer>
static void Run(const std::vector<std::string>& docs, const Tokenizer& tok, bool vec)
{
  Encoder enc;
  if (vec)
  {
    std::vector<std::vector<double>> out;
    enc.Encode(docs, out, tok);
  }
  else
  {
    arma::mat out;
    enc.Encode(docs, out, tok);
  }
}

template<typename Tokenizer>
static void Pick(uint8_t p, const std::vector<std::string>& docs, const Tokenizer& tok)
{
  const bool vec = p & 4;
  switch (p & 3)
  {
    case 0: Run<mlpack::DictionaryEncoding<typename Tokenizer::TokenType>>(docs, tok, vec); break;
    case 1: Run<mlpack::BagOfWordsEncoding<typename Tokenizer::TokenType>>(docs, tok, vec); break;
    default: Run<mlpack::TfIdfEncoding<typename Tokenizer::TokenType>>(docs, tok, vec); break;
  }
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
  if (size < 1)
    return -1;
  const uint8_t sel = data[0];
  std::vector<std::string> docs;
  std::string cur;
  for (size_t i = 1; i < size; ++i)
  {
    if (data[i] == '\n') { docs.push_back(cur); cur.clear(); }
    else cur.push_back((char) data[i]);
  }
  docs.push_back(cur);
  try
  {
    if (sel & 8)
      Pick(sel, docs, mlpack::CharExtract());
    else
      Pick(sel, docs, mlpack::SplitByAnyOf(" .,\"\t"));
  }
  catch (const std::exception&) { }
  return 0;
}
