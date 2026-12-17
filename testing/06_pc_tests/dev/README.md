# Development tests

These tests were used while building the firmware. They need debug hooks that
were taken out of the final firmware (game state names, the debug log,
Game_SetLevel and the Ai_SetEval tuning hook), so build them against the
earlier firmware in commit c3b8410.

- test_game_flow.c: plays full games on a simulated board (fake clock and sensors).
- test_ai_check.c: checks alpha-beta gives the same move as plain minimax.
- weight_match.c: plays weight tables against each other to pick the AI weights.