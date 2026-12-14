#include "save.h"

#include <stdio.h>
#include <string.h>

bool chess_save_game(const char *path, const GameState *game) {
  if (path == NULL || path[0] == '\0' || !chess_state_is_valid(game)) {
    return false;
  }

  FILE *file = fopen(path, "w");
  if (file == NULL) {
    return false;
  }

  bool success = fprintf(file, "CHESS_ROYALE_SAVE 1\n%d %d %d %d %d\n",
                         (int)game->mode, (int)game->theme,
                         (int)game->current_player, game->game_over ? 1 : 0,
                         (int)game->winner) >= 0;
  for (int row = 0; success && row < CHESS_BOARD_SIZE; row++) {
    for (int file_index = 0; success && file_index < CHESS_BOARD_SIZE; file_index++) {
      const Piece piece = game->board[row][file_index];
      success = fprintf(file, "%d %d%c", (int)piece.type, (int)piece.color,
                        file_index == CHESS_BOARD_SIZE - 1 ? '\n' : ' ') >= 0;
    }
  }

  if (fclose(file) != 0) {
    success = false;
  }
  return success;
}

bool chess_load_game(const char *path, GameState *game) {
  if (path == NULL || path[0] == '\0' || game == NULL) {
    return false;
  }

  FILE *file = fopen(path, "r");
  if (file == NULL) {
    return false;
  }

  char header[32];
  int version;
  int mode;
  int theme;
  int current_player;
  int game_over;
  int winner;
  GameState candidate = {0};
  bool valid = fscanf(file, "%31s %d", header, &version) == 2 &&
               strcmp(header, "CHESS_ROYALE_SAVE") == 0 &&
               version == 1 &&
               fscanf(file, "%d %d %d %d %d", &mode, &theme, &current_player,
                      &game_over, &winner) == 5 &&
               (game_over == 0 || game_over == 1);

  if (valid) {
    candidate.mode = (GameMode)mode;
    candidate.theme = (Theme)theme;
    candidate.current_player = (Side)current_player;
    candidate.game_over = game_over != 0;
    candidate.winner = (Side)winner;

    for (int row = 0; valid && row < CHESS_BOARD_SIZE; row++) {
      for (int file_index = 0; valid && file_index < CHESS_BOARD_SIZE; file_index++) {
        int type;
        int color;
        if (fscanf(file, "%d %d", &type, &color) != 2 ||
            type < PIECE_EMPTY || type > PIECE_KNIGHT ||
            color < COLOR_WHITE || color > COLOR_BLACK) {
          valid = false;
          break;
        }
        candidate.board[row][file_index] = (Piece){(PieceType)type, (Side)color};
      }
    }
  }

  char trailing;
  if (valid && fscanf(file, " %c", &trailing) == 1) {
    valid = false;
  }
  if (ferror(file)) {
    valid = false;
  }
  if (fclose(file) != 0) {
    valid = false;
  }

  if (!valid || !chess_state_is_valid(&candidate)) {
    return false;
  }
  *game = candidate;
  return true;
}
