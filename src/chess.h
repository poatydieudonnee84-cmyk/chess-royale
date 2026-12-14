#ifndef CHESS_ROYALE_CHESS_H
#define CHESS_ROYALE_CHESS_H

#include <stdbool.h>
#include <stddef.h>

#define CHESS_BOARD_SIZE 8
#define CHESS_PIECES_PER_SIDE 4
#define CHESS_MAX_MOVES (CHESS_BOARD_SIZE * CHESS_BOARD_SIZE * CHESS_BOARD_SIZE * CHESS_BOARD_SIZE)

typedef enum {
  PIECE_EMPTY = 0,
  PIECE_ROOK,
  PIECE_QUEEN,
  PIECE_BISHOP,
  PIECE_KNIGHT
} PieceType;

typedef enum {
  COLOR_WHITE = 0,
  COLOR_BLACK = 1
} Side;

typedef enum {
  GAME_LOCAL = 0,
  GAME_COMPUTER = 1
} GameMode;

typedef enum {
  THEME_ROYAL_BLUE = 0,
  THEME_EMERALD,
  THEME_CLASSIC,
  THEME_LAVENDER,
  THEME_BLACK_EDITION,
  THEME_COUNT
} Theme;

typedef struct {
  PieceType type;
  Side color;
} Piece;

typedef struct {
  int from_x;
  int from_y;
  int to_x;
  int to_y;
} Move;

typedef struct {
  Piece board[CHESS_BOARD_SIZE][CHESS_BOARD_SIZE];
  Side current_player;
  GameMode mode;
  Theme theme;
  bool game_over;
  Side winner;
} GameState;

void chess_init_game(GameState *game, GameMode mode, Theme theme);
bool chess_is_valid_move(const GameState *game, Move move);
bool chess_play_move(GameState *game, Move move);
size_t chess_list_legal_moves(const GameState *game, Move *moves, size_t capacity);
bool chess_find_ai_move(const GameState *game, Move *move);
bool chess_state_is_valid(const GameState *game);
int chess_count_pieces(const GameState *game, Side color);
Side chess_other_color(Side color);

#endif
