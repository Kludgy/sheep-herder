#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>

#include "sim/tuning.hpp"

TEST_CASE("setTuning updates and clamps fields") {
  sim::TuningConfig tuning;

  sim::setTuning(tuning, sim::TuningKey::FleeWeight, 7.0f);
  REQUIRE(tuning.fleeWeight == Catch::Approx(7.0f));

  sim::setTuning(tuning, sim::TuningKey::MergeThreshold, 0.0f);
  REQUIRE(tuning.mergeThreshold == Catch::Approx(2.0f));
}
