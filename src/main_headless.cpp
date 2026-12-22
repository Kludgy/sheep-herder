#include "sim/world.hpp"

#include <cstdlib>
#include <string>

namespace {

// Parses --headless-frames=N; returns 600 when the flag is absent.
int parseHeadlessFrames(int argc, char** argv) {
  const std::string prefix = "--headless-frames=";
  for (int i = 1; i < argc; ++i) {
    const std::string arg{argv[i]};
    if (arg.rfind(prefix, 0) == 0) {
      return std::atoi(arg.substr(prefix.size()).c_str());
    }
  }
  return 600;
}

}  // namespace

int main(int argc, char** argv) {
  const int headlessFrames = parseHeadlessFrames(argc, argv);

  sim::World world;
  world.showTitle();
  world.confirm();
  world.confirm();
  world.tryBuySheep();

  for (int frame = 0; frame < headlessFrames; ++frame) {
    world.update(1.0f / 60.0f);
  }

  return 0;
}
