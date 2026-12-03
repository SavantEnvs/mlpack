// Known-answer functional checks of mlpack's file loaders and trees (the same public API the fuzz
// targets drive), run by mayhem/test.sh. Each CHECK prints "PASS <name>" or "FAIL <name>"; the
// fixtures are upstream's own src/mlpack/tests/data files.
#include <mlpack/core.hpp>
#include <mlpack/methods/neighbor_search.hpp>
#include <mlpack/methods/decision_tree.hpp>
#include <cmath>
#include <cstdio>
#include <string>

static int passed = 0, failed = 0;
#define CHECK(name, cond) do { bool ok_ = false; try { ok_ = (cond); } catch (const std::exception& e) \
  { std::printf("exception in %s: %s\n", name, e.what()); } \
  std::printf("%s %s\n", ok_ ? "PASS" : "FAIL", name); ok_ ? ++passed : ++failed; } while (0)

static bool Near(double a, double b) { return std::fabs(a - b) < 1e-9; }

int main(int argc, char** argv)
{
  const std::string d = (argc > 1) ? argv[1] : "src/mlpack/tests/data";
  const std::string tmp = (argc > 2) ? argv[2] : "/tmp";
  mlpack::Log::Warn.ignoreInput = true;

  {
    arma::mat m; mlpack::TextOptions o; o.Fatal() = false;
    bool ok = mlpack::Load(d + "/iris.csv", m, o);
    CHECK("iris_csv_shape", ok && m.n_rows == 4 && m.n_cols == 150);
    CHECK("iris_csv_values", Near(m(0, 0), 5.1) && Near(m(1, 0), 3.5) && Near(m(3, 1), 0.2)
        && Near(m(0, 149), 5.9));
    CHECK("iris_csv_sum", std::fabs(arma::accu(m) - 2078.2) < 1e-6);
  }
  {
    arma::mat m; mlpack::TextOptions o; o.Fatal() = false; o.NoTranspose() = true;
    bool ok = mlpack::Load(d + "/iris.csv", m, o);
    CHECK("iris_csv_notranspose", ok && m.n_rows == 150 && m.n_cols == 4 && Near(m(0, 1), 3.5));
  }
  {
    arma::mat m; mlpack::TextOptions o; o.Fatal() = false; o.Categorical() = true;
    bool ok = mlpack::Load(d + "/braziltourism.arff", m, o);
    CHECK("arff_shape", ok && m.n_rows == 8 && m.n_cols == 178);
    CHECK("arff_categorical", o.DatasetInfo().Type(4) == mlpack::Datatype::categorical &&
        o.DatasetInfo().Type(0) == mlpack::Datatype::numeric && o.DatasetInfo().NumMappings(4) == 2);
  }
  {
    // Categorical CSV written by the test: strings map to 0..k-1 in order of appearance.
    const std::string p = tmp + "/mlpack_selftest_cat.csv";
    FILE* f = std::fopen(p.c_str(), "w");
    std::fputs("1,red\n2,blue\n3,red\n4,green\n", f); std::fclose(f);
    arma::mat m; mlpack::TextOptions o; o.Fatal() = false; o.Categorical() = true;
    bool ok = mlpack::Load(p, m, o);
    CHECK("categorical_csv", ok && m.n_rows == 2 && m.n_cols == 4 && Near(m(0, 3), 4)
        && Near(m(1, 0), m(1, 2)) && m(1, 0) != m(1, 1) && o.DatasetInfo().NumMappings(1) == 3
        && o.DatasetInfo().UnmapString((size_t) m(1, 3), 1) == "green");
    std::remove(p.c_str());
  }
  {
    arma::Mat<unsigned char> m; mlpack::ImageOptions o; o.Fatal() = false;
    bool ok = mlpack::Load(d + "/test_image.png", m, o);
    CHECK("png_shape", ok && m.n_rows == 50 * 50 * 3 && m.n_cols == 1 && o.Width() == 50
        && o.Height() == 50 && o.Channels() == 3);
  }
  {
    arma::mat m; mlpack::AudioOptions o; o.Fatal() = false;
    bool ok = mlpack::Load(d + "/collectathon_1_sec.wav", m, o);
    CHECK("wav_load", ok && m.n_elem > 0 && o.SampleRate() > 0 && o.Channels() >= 1);
    arma::mat m3; mlpack::AudioOptions o3; o3.Fatal() = false;
    bool ok3 = mlpack::Load(d + "/collectathon_1_sec.mp3", m3, o3);
    CHECK("mp3_load", ok3 && m3.n_elem > 0 && o3.SampleRate() == o.SampleRate());
  }
  {
    // Octree with more identical points than the leaf size (upstream fix e2caaf3cfe).
    arma::mat m(2, 6); m.fill(1.0); m(0, 5) = 3.0; m(1, 5) = 4.0;
    mlpack::Octree<> t(m, 2);
    CHECK("octree_duplicates", t.NumDescendants() == 6);
    mlpack::KNN knn(m);
    arma::Mat<size_t> n; arma::mat dist;
    knn.Search(1, n, dist);
    CHECK("knn_distances", Near(dist(0, 0), 0.0) && Near(dist(0, 5), std::sqrt(4.0 + 9.0)));
  }
  {
    // Model save / load round trip through all three cereal archives.
    arma::mat x = { { 0, 1, 2, 3, 10, 11, 12, 13 } };
    arma::Row<size_t> y = { 0, 0, 0, 0, 1, 1, 1, 1 };
    mlpack::DecisionTree<> tree(x, y, 2, 1);
    for (const char* ext : { ".json", ".xml", ".bin" })
    {
      const std::string p = tmp + "/mlpack_selftest_model" + ext;
      mlpack::DecisionTree<> t2;
      bool ok = mlpack::Save(p, tree, mlpack::NoFatal) && mlpack::Load(p, t2, mlpack::NoFatal);
      arma::Row<size_t> pred;
      if (ok) t2.Classify(x, pred);
      CHECK((std::string("model_roundtrip") + ext).c_str(),
          ok && pred.n_elem == 8 && pred[0] == 0 && pred[7] == 1);
      std::remove(p.c_str());
    }
  }
  {
    std::vector<std::string> docs = { "a b a", "b c" };
    arma::mat out;
    mlpack::DictionaryEncoding<mlpack::SplitByAnyOf::TokenType> enc;
    enc.Encode(docs, out, mlpack::SplitByAnyOf(" "));
    CHECK("dictionary_encoding", out.n_rows == 3 && out.n_cols == 2 && Near(out(0, 0), 1) &&
        Near(out(1, 0), 2) && Near(out(2, 0), 1) && Near(out(0, 1), 2) && Near(out(1, 1), 3) &&
        Near(out(2, 1), 0));
  }
  std::printf("SELFTEST passed=%d failed=%d\n", passed, failed);
  return failed ? 1 : 0;
}
