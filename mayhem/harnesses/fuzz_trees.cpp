// Space trees built from a loaded CSV: mlpack::Load() then Octree / KDTree / BallTree /
// CoverTree / RTree / R*Tree / XTree / HilbertRTree / R+Tree / VPTree / SpillTree, followed by a
// k=1 nearest-neighbour search and a range search on the same data. Byte 0 picks the tree
// (low nibble) and the leaf size (high bits) of the trees the searches use. The Octree path reaches upstream fix e2caaf3cfe
// (more identical points than maxLeafSize).
#include "fuzz_common.hpp"
#include <mlpack/methods/neighbor_search.hpp>
#include <mlpack/methods/range_search.hpp>

extern "C" int LLVMFuzzerInitialize(int*, char***) { fuzz::fuzz_init(); return 0; }

// Builds the reference trees with the byte-0 leaf size and hands them to the searches. CoverTree
// has no leaf size (its second constructor argument is the expansion base), so it keeps defaults.
template<template<typename, typename, typename> class TreeType, bool LeafSized = true>
static void Search(const arma::mat& m, size_t leaf)
{
  using KNN = mlpack::NeighborSearch<mlpack::NearestNeighborSort,
      mlpack::EuclideanDistance, arma::mat, TreeType>;
  using RS = mlpack::RangeSearch<mlpack::EuclideanDistance, arma::mat, TreeType>;
  arma::Mat<size_t> neighbors;
  arma::mat distances;
  std::vector<std::vector<size_t>> rn;
  std::vector<std::vector<double>> rd;
  if constexpr (LeafSized)
  {
    KNN knn(typename KNN::Tree(m, leaf), mlpack::DUAL_TREE_MODE);
    knn.Search(1, neighbors, distances);
    RS rs(typename RS::Tree(m, leaf), mlpack::DUAL_TREE);
    rs.Search(mlpack::Range(0.0, 1.0), rn, rd);
  }
  else
  {
    (void) leaf;
    KNN knn(m, mlpack::DUAL_TREE_MODE);
    knn.Search(1, neighbors, distances);
    RS rs(m, false, false);
    rs.Search(mlpack::Range(0.0, 1.0), rn, rd);
  }
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
  if (size < 1)
    return -1;
  const uint8_t sel = data[0];
  fuzz::TempFile f(data + 1, size - 1, ".csv");
  if (!f.ok)
    return 0;
  mlpack::TextOptions opts;
  opts.Fatal() = false;
  arma::mat m;
  try
  {
    if (!mlpack::Load(f.path, m, opts))
      return 0;
  }
  catch (const std::exception&) { return 0; }
  // Keep tree building bounded: tree construction is super-linear in the point count.
  if (m.n_elem == 0 || m.n_cols < 2 || m.n_elem > 4096 || m.n_rows > 16)
    return 0;
  const size_t leaf = 1 + ((sel >> 4) & 7);
  try
  {
    switch (sel & 0xF)
    {
      case 0: { mlpack::Octree<> t(m, leaf); Search<mlpack::Octree>(m, leaf); break; }
      case 1: { mlpack::KDTree<mlpack::EuclideanDistance, mlpack::EmptyStatistic, arma::mat> t(m, leaf);
                Search<mlpack::KDTree>(m, leaf); break; }
      case 2: Search<mlpack::BallTree>(m, leaf); break;
      case 3: Search<mlpack::StandardCoverTree, false>(m, leaf); break;
      case 4: Search<mlpack::RTree>(m, leaf); break;
      case 5: Search<mlpack::RStarTree>(m, leaf); break;
      case 6: Search<mlpack::XTree>(m, leaf); break;
      case 7: Search<mlpack::HilbertRTree>(m, leaf); break;
      case 8: Search<mlpack::RPlusTree>(m, leaf); break;
      case 9: Search<mlpack::RPlusPlusTree>(m, leaf); break;
      case 10: Search<mlpack::VPTree>(m, leaf); break;
      case 11: Search<mlpack::MaxRPTree>(m, leaf); break;
      case 12: Search<mlpack::RPTree>(m, leaf); break;
      case 13: Search<mlpack::UBTree>(m, leaf); break;
      default: { mlpack::Octree<> t(m, leaf); Search<mlpack::Octree>(m, leaf); break; }
    }
  }
  catch (const std::exception&) { }
  return 0;
}
