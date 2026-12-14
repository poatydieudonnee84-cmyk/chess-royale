#include "chess.h"
#include "save.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;

#define CHECK(...)                                                              \
  do {                                                                          \
    if (!(__VA_ARGS__)) {                                                       \
      fprintf(stderr, "Echec ligne %d : %s\n", __LINE__, #__VA_ARGS__);         \
      failures++;                                                               \
    }                                                                           \
  } while (0)

static void clear_board(GameState *game) {
  memset(game->board, 0, sizeof(game->board));
  game->current_player = COLOR_WHITE;
  game->game_over = false;
  game->winner = COLOR_WHITE;
}

static void test_initial_position_and_piece_rules(void) {
  GameState game;
  chess_init_game(&game, GAME_LOCAL, THEME_CLASSIC);

  CHECK(chess_count_pieces(&game, COLOR_WHITE) == 4);
  CHECK(chess_count_pieces(&game, COLOR_BLACK) == 4);
  CHECK(game.board[7][0].type == PIECE_ROOK);
  CHECK(game.board[7][1].type == PIECE_KNIGHT);
  CHECK(game.board[7][2].type == PIECE_BISHOP);
  CHECK(game.board[7][3].type == PIECE_QUEEN);
  CHECK(game.board[0][0].color == COLOR_BLACK);
  CHECK(!chess_is_valid_move(&game, (Move){0, 7, 3, 7}));
  CHECK(!chess_is_valid_move(&game, (Move){0, 7, 1, 6}));
  CHECK(chess_is_valid_move(&game, (Move){1, 7, 2, 5}));
  CHECK(chess_is_valid_move(&game, (Move){2, 7, 5, 4}));
  CHECK(chess_is_valid_move(&game, (Move){3, 7, 3, 3}));
  CHECK(chess_is_valid_move(&game, (Move){3, 7, 5, 5}));
  CHECK(!chess_is_valid_move(&game, (Move){2, 7, 2, 5}));
  CHECK(!chess_is_valid_move(&game, (Move){0, 0, 0, 1}));

  game.board[6][0] = (Piece){PIECE_KNIGHT, COLOR_WHITE};
  CHECK(!chess_is_valid_move(&game, (Move){0, 7, 0, 4}));
}

static void test_turns_capture_and_victory(void) {
  GameState game;
  chess_init_game(&game, GAME_LOCAL, THEME_EMERALD);
  CHECK(chess_play_move(&game, (Move){1, 7, 2, 5}));
  CHECK(game.current_player == COLOR_BLACK);
  CHECK(!chess_play_move(&game, (Move){0, 7, 0, 5}));

  clear_board(&game);
  game.mode = GAME_LOCAL;
  game.theme = THEME_CLASSIC;
  game.board[7][0] = (Piece){PIECE_ROOK, COLOR_WHITE};
  game.board[6][0] = (Piece){PIECE_QUEEN, COLOR_BLACK};
  CHECK(chess_play_move(&game, (Move){0, 7, 0, 6}));
  CHECK(game.game_over);
  CHECK(game.winner == COLOR_WHITE);
  CHECK(chess_count_pieces(&game, COLOR_BLACK) == 0);
  CHECK(!chess_play_move(&game, (Move){0, 6, 1, 6}));
}

static void test_computer_move_is_legal(void) {
  GameState game;
  chess_init_game(&game, GAME_COMPUTER, THEME_ROYAL_BLUE);
  CHECK(chess_play_move(&game, (Move){1, 7, 2, 5}));

  Move computer_move;
  CHECK(chess_find_ai_move(&game, &computer_move));
  CHECK(chess_is_valid_move(&game, computer_move));
  CHECK(chess_play_move(&game, computer_move));
  CHECK(game.current_player == COLOR_WHITE);
  CHECK(!chess_find_ai_move(&game, &computer_move));
}

static bool states_match(const GameState *left, const GameState *right) {
  return memcmp(left->board, right->board, sizeof(left->board)) == 0 &&
         left->current_player == right->current_player &&
         left->mode == right->mode &&
         left->theme == right->theme &&
         left->game_over == right->game_over &&
         left->winner == right->winner;
}

static void test_save_load_and_reject_corrupt_file(void) {
  const char *path = "chess-royale-test-save.tmp";
  GameState original;
  chess_init_game(&original, GAME_COMPUTER, THEME_BLACK_EDITION);
  CHECK(chess_play_move(&original, (Move){1, 7, 2, 5}));
  CHECK(chess_save_game(path, &original));

  GameState loaded = {0};
  CHECK(chess_load_game(path, &loaded));
  CHECK(states_match(&original, &loaded));

  FILE *file = fopen(path, "w");
  CHECK(file != NULL);
  if (file != NULL) {
    fputs("not a chess save\n", file);
    CHECK(fclose(file) == 0);
  }

  GameState unchanged = loaded;
  CHECK(!chess_load_game(path, &loaded));
  CHECK(states_match(&unchanged, &loaded));

  GameState impossible = original;
  memset(impossible.board, 0, sizeof(impossible.board));
  CHECK(!chess_state_is_valid(&impossible));
  CHECK(remove(path) == 0);
}

int main(void) {
  test_initial_position_and_piece_rules();
  test_turns_capture_and_victory();
  test_computer_move_is_legal();
  test_save_load_and_reject_corrupt_file();

  if (failures != 0) {
    fprintf(stderr, "%d test(s) en echec.\n", failures);
    return EXIT_FAILURE;
  }
  puts("Tous les tests Chess Royale ont réussi.");
  return EXIT_SUCCESS;
}
