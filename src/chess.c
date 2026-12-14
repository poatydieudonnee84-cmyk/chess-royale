#include "chess.h"

#include <stdlib.h>
#include <string.h>

static bool is_inside_board(int x, int y) {
  return x >= 0 && x < CHESS_BOARD_SIZE && y >= 0 && y < CHESS_BOARD_SIZE;
}

Side chess_other_color(Side color) {
  return color == COLOR_WHITE ? COLOR_BLACK : COLOR_WHITE;
}

void chess_init_game(GameState *game, GameMode mode, Theme theme) {
  if (game == NULL) {
    return;
  }

  memset(game, 0, sizeof(*game));
  game->current_player = COLOR_WHITE;
  game->mode = mode;
  game->theme = theme;
  game->winner = COLOR_WHITE;

  for (int file = 0; file < CHESS_PIECES_PER_SIDE; file++) {
    PieceType type;
    switch (file) {
      case 0:
        type = PIECE_ROOK;
        break;
      case 1:
        type = PIECE_KNIGHT;
        break;
      case 2:
        type = PIECE_BISHOP;
        break;
      default:
        type = PIECE_QUEEN;
        break;
    }

    game->board[CHESS_BOARD_SIZE - 1][file] = (Piece){type, COLOR_WHITE};
    game->board[0][file] = (Piece){type, COLOR_BLACK};
  }
}

static bool path_is_clear(const GameState *game, Move move) {
  const int dx = move.to_x - move.from_x;
  const int dy = move.to_y - move.from_y;
  const int step_x = (dx > 0) - (dx < 0);
  const int step_y = (dy > 0) - (dy < 0);
  int x = move.from_x + step_x;
  int y = move.from_y + step_y;

  while (x != move.to_x || y != move.to_y) {
    if (game->board[y][x].type != PIECE_EMPTY) {
      return false;
    }
    x += step_x;
    y += step_y;
  }
  return true;
}

bool chess_is_valid_move(const GameState *game, Move move) {
  if (game == NULL || game->game_over ||
      !is_inside_board(move.from_x, move.from_y) ||
      !is_inside_board(move.to_x, move.to_y) ||
      (move.from_x == move.to_x && move.from_y == move.to_y)) {
    return false;
  }

  const Piece piece = game->board[move.from_y][move.from_x];
  const Piece target = game->board[move.to_y][move.to_x];
  if (piece.type == PIECE_EMPTY || piece.color != game->current_player ||
      (target.type != PIECE_EMPTY && target.color == piece.color)) {
    return false;
  }

  const int dx = move.to_x - move.from_x;
  const int dy = move.to_y - move.from_y;
  const int abs_dx = abs(dx);
  const int abs_dy = abs(dy);
  bool follows_piece_rule = false;
  bool needs_clear_path = false;

  switch (piece.type) {
    case PIECE_ROOK:
      follows_piece_rule = (dx == 0) != (dy == 0);
      needs_clear_path = follows_piece_rule;
      break;
    case PIECE_BISHOP:
      follows_piece_rule = abs_dx == abs_dy;
      needs_clear_path = follows_piece_rule;
      break;
    case PIECE_QUEEN:
      follows_piece_rule = ((dx == 0) != (dy == 0)) || abs_dx == abs_dy;
      needs_clear_path = follows_piece_rule;
      break;
    case PIECE_KNIGHT:
      follows_piece_rule = (abs_dx == 1 && abs_dy == 2) ||
                           (abs_dx == 2 && abs_dy == 1);
      break;
    case PIECE_EMPTY:
    default:
      return false;
  }

  return follows_piece_rule && (!needs_clear_path || path_is_clear(game, move));
}

int chess_count_pieces(const GameState *game, Side color) {
  if (game == NULL || (color != COLOR_WHITE && color != COLOR_BLACK)) {
    return 0;
  }

  int count = 0;
  for (int row = 0; row < CHESS_BOARD_SIZE; row++) {
    for (int file = 0; file < CHESS_BOARD_SIZE; file++) {
      const Piece piece = game->board[row][file];
      if (piece.type != PIECE_EMPTY && piece.color == color) {
        count++;
      }
    }
  }
  return count;
}

bool chess_play_move(GameState *game, Move move) {
  if (!chess_is_valid_move(game, move)) {
    return false;
  }

  const Piece moving_piece = game->board[move.from_y][move.from_x];
  game->board[move.to_y][move.to_x] = moving_piece;
  game->board[move.from_y][move.from_x] = (Piece){PIECE_EMPTY, COLOR_WHITE};

  const Side opponent = chess_other_color(moving_piece.color);
  if (chess_count_pieces(game, opponent) == 0) {
    game->game_over = true;
    game->winner = moving_piece.color;
  } else {
    game->current_player = opponent;
  }
  return true;
}

size_t chess_list_legal_moves(const GameState *game, Move *moves, size_t capacity) {
  if (game == NULL || game->game_over || (moves == NULL && capacity > 0)) {
    return 0;
  }

  size_t count = 0;
  for (int from_y = 0; from_y < CHESS_BOARD_SIZE; from_y++) {
    for (int from_x = 0; from_x < CHESS_BOARD_SIZE; from_x++) {
      for (int to_y = 0; to_y < CHESS_BOARD_SIZE; to_y++) {
        for (int to_x = 0; to_x < CHESS_BOARD_SIZE; to_x++) {
          Move move = {from_x, from_y, to_x, to_y};
          if (chess_is_valid_move(game, move)) {
            if (count < capacity) {
              moves[count] = move;
            }
            count++;
          }
        }
      }
    }
  }
  return count;
}

static int piece_value(PieceType type) {
  switch (type) {
    case PIECE_QUEEN:
      return 9;
    case PIECE_ROOK:
      return 5;
    case PIECE_BISHOP:
      return 3;
    case PIECE_KNIGHT:
      return 3;
    case PIECE_EMPTY:
    default:
      return 0;
  }
}

bool chess_find_ai_move(const GameState *game, Move *move) {
  if (game == NULL || move == NULL || game->mode != GAME_COMPUTER ||
      game->current_player != COLOR_BLACK || game->game_over) {
    return false;
  }

  Move legal_moves[CHESS_MAX_MOVES];
  const size_t count = chess_list_legal_moves(game, legal_moves, CHESS_MAX_MOVES);
  if (count == 0) {
    return false;
  }

  size_t best_index = 0;
  int best_score = -1;
  for (size_t index = 0; index < count; index++) {
    const Move candidate = legal_moves[index];
    const Piece target = game->board[candidate.to_y][candidate.to_x];
    const int score = piece_value(target.type);
    if (score > best_score) {
      best_score = score;
      best_index = index;
    }
  }

  *move = legal_moves[best_index];
  return true;
}

bool chess_state_is_valid(const GameState *game) {
  if (game == NULL ||
      (game->current_player != COLOR_WHITE && game->current_player != COLOR_BLACK) ||
      (game->mode != GAME_LOCAL && game->mode != GAME_COMPUTER) ||
      game->theme < THEME_ROYAL_BLUE || game->theme >= THEME_COUNT) {
    return false;
  }

  bool seen[2][PIECE_KNIGHT + 1] = {{false}};
  int pieces_by_color[2] = {0, 0};
  for (int row = 0; row < CHESS_BOARD_SIZE; row++) {
    for (int file = 0; file < CHESS_BOARD_SIZE; file++) {
      const Piece piece = game->board[row][file];
      if (piece.type == PIECE_EMPTY) {
        continue;
      }
      if (piece.type < PIECE_ROOK || piece.type > PIECE_KNIGHT ||
          (piece.color != COLOR_WHITE && piece.color != COLOR_BLACK)) {
        return false;
      }
      if (seen[piece.color][piece.type]) {
        return false;
      }
      seen[piece.color][piece.type] = true;
      pieces_by_color[piece.color]++;
    }
  }

  if (pieces_by_color[COLOR_WHITE] > CHESS_PIECES_PER_SIDE ||
      pieces_by_color[COLOR_BLACK] > CHESS_PIECES_PER_SIDE) {
    return false;
  }

  if (!game->game_over &&
      (pieces_by_color[COLOR_WHITE] == 0 || pieces_by_color[COLOR_BLACK] == 0)) {
    return false;
  }

  if (game->game_over) {
    if ((game->winner != COLOR_WHITE && game->winner != COLOR_BLACK) ||
        pieces_by_color[game->winner] == 0 ||
        pieces_by_color[chess_other_color(game->winner)] != 0) {
      return false;
    }
  }
  return true;
}
