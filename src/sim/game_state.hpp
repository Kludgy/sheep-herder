#pragma once

namespace sim {

enum class GameState { TitleScreen, LevelIntro, Playing, LevelComplete, GameOver };

inline constexpr float kLevelIntroSeconds = 2.0f;

inline GameState nextStateOnConfirm(GameState s) {
  switch (s) {
    case GameState::TitleScreen:
      return GameState::LevelIntro;
    case GameState::LevelIntro:
      return GameState::Playing;
    case GameState::Playing:
      return GameState::Playing;
    case GameState::LevelComplete:
      return GameState::LevelIntro;
    case GameState::GameOver:
      return GameState::TitleScreen;
  }
  return GameState::TitleScreen;
}

inline const char* gameStateName(GameState s) {
  switch (s) {
    case GameState::TitleScreen:
      return "TitleScreen";
    case GameState::LevelIntro:
      return "LevelIntro";
    case GameState::Playing:
      return "Playing";
    case GameState::LevelComplete:
      return "LevelComplete";
    case GameState::GameOver:
      return "GameOver";
  }
  return "Unknown";
}

}  // namespace sim
