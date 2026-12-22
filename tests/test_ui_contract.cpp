#include <catch2/catch_test_macros.hpp>

#include "sim/ui_contract.hpp"

TEST_CASE("ui contract defaults are inert") {
  const sim::UiCommand command;
  REQUIRE(command.type == sim::UiCommand::Type::Confirm);

  const sim::UiSnapshot snapshot;
  REQUIRE(snapshot.level == 1);
  for (int tier = 0; tier <= sim::kMaxSheepTier; ++tier) {
    REQUIRE(snapshot.tierCounts[tier] == 0);
  }
}
