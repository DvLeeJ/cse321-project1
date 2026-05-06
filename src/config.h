#ifndef CONFIG_H
#define CONFIG_H

#include <string>
#include <vector>

namespace config {

inline constexpr int kDefaultOrder = 3;
inline constexpr int kDefaultSearchSampleSize = 10000;
inline constexpr int kDefaultDeleteCount = 2000;
inline constexpr int kDefaultRandomSeed = 321;
inline constexpr int kRecommendedMaxGpaTimes10 = 43;
inline const std::vector<int> kDefaultOrders = {3, 5, 10};
inline const std::string kDataPath = "data/student.csv";
inline const std::string kResultsInsertionDir = "results/insertion/";
inline const std::string kResultsSearchDir = "results/search/";
inline const std::string kResultsRangeQueryDir = "results/range_query/";
inline const std::string kResultsDeletionDir = "results/deletion/";

}  // namespace config

#endif
