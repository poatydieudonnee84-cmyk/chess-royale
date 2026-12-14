#ifndef CHESS_ROYALE_SAVE_H
#define CHESS_ROYALE_SAVE_H

#include "chess.h"

bool chess_save_game(const char *path, const GameState *game);
bool chess_load_game(const char *path, GameState *game);

#endif
