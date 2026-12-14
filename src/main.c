#include "chess.h"
#include "save.h"

#include "raylib.h"

#include <stdio.h>

#define WINDOW_WIDTH 1120
#define WINDOW_HEIGHT 780
#define BOARD_X 54
#define BOARD_Y 128
#define SQUARE_SIZE 70
#define SAVE_PATH "chess-royale-save.txt"

typedef enum {
  SCREEN_HOME,
  SCREEN_MODE,
  SCREEN_THEMES,
  SCREEN_GAME,
  SCREEN_PAUSE
} Screen;

typedef struct {
  const char *name;
  Color background;
  Color panel;
  Color light_square;
  Color dark_square;
  Color accent;
  Color text;
  Color muted;
  Color highlight;
} Palette;

static const Palette palettes[THEME_COUNT] = {
  {"Royal Blue", {16, 27, 54, 255}, {25, 40, 74, 255}, {224, 213, 178, 255},
   {51, 72, 113, 255}, {218, 180, 95, 255}, {247, 244, 234, 255},
   {177, 190, 214, 255}, {230, 199, 112, 115}},
  {"Emerald", {21, 47, 42, 255}, {31, 66, 57, 255}, {226, 218, 190, 255},
   {67, 117, 91, 255}, {118, 205, 152, 255}, {246, 245, 230, 255},
   {181, 207, 190, 255}, {243, 215, 112, 115}},
  {"Classic", {50, 39, 31, 255}, {68, 52, 41, 255}, {237, 222, 194, 255},
   {132, 91, 66, 255}, {195, 139, 75, 255}, {250, 245, 233, 255},
   {204, 190, 171, 255}, {249, 218, 100, 115}},
  {"Lavender", {44, 37, 63, 255}, {61, 52, 82, 255}, {239, 233, 246, 255},
   {135, 117, 166, 255}, {195, 169, 239, 255}, {251, 248, 255, 255},
   {202, 193, 221, 255}, {244, 221, 116, 115}},
  {"Black Edition", {18, 19, 22, 255}, {34, 36, 41, 255}, {192, 196, 203, 255},
   {65, 69, 77, 255}, {173, 184, 199, 255}, {245, 247, 250, 255},
   {166, 172, 182, 255}, {228, 199, 117, 115}}
};

static GameState game;
static Screen screen = SCREEN_HOME;
static Screen return_screen = SCREEN_HOME;
static int selected_x = -1;
static int selected_y = -1;
static char message[160] = "";

static Rectangle make_button(float x, float y, float width, float height) {
  return (Rectangle){x, y, width, height};
}

static bool button_clicked(Rectangle bounds) {
  return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
         CheckCollisionPointRec(GetMousePosition(), bounds);
}

static void draw_button(Rectangle bounds, const char *label, const Palette *palette,
                        bool primary) {
  const bool hovered = CheckCollisionPointRec(GetMousePosition(), bounds);
  Color fill = primary ? palette->accent : palette->panel;
  Color text = primary ? palette->background : palette->text;
  if (hovered) {
    fill = primary ? Fade(palette->accent, 0.82f) : Fade(palette->accent, 0.3f);
  }

  DrawRectangleRounded(bounds, 0.16f, 8, fill);
  if (!primary) {
    DrawRectangleRoundedLinesEx(bounds, 0.16f, 8, 1.0f, Fade(palette->muted, 0.65f));
  }
  const int text_width = MeasureText(label, 20);
  DrawText(label, (int)(bounds.x + (bounds.width - text_width) / 2),
           (int)(bounds.y + (bounds.height - 20) / 2), 20, text);
}

static const char *piece_name(PieceType type) {
  switch (type) {
    case PIECE_ROOK:
      return "Tour";
    case PIECE_QUEEN:
      return "Reine";
    case PIECE_BISHOP:
      return "Fou";
    case PIECE_KNIGHT:
      return "Cavalier";
    case PIECE_EMPTY:
    default:
      return "";
  }
}

static const char *piece_symbol(PieceType type) {
  switch (type) {
    case PIECE_ROOK:
      return "T";
    case PIECE_QUEEN:
      return "D";
    case PIECE_BISHOP:
      return "F";
    case PIECE_KNIGHT:
      return "C";
    case PIECE_EMPTY:
    default:
      return "";
  }
}

static const char *side_name(Side side) {
  return side == COLOR_WHITE ? "Blancs" : "Noirs";
}

static void draw_heading(const char *title, const char *subtitle,
                         const Palette *palette) {
  DrawText("CHESS ROYALE", 76, 62, 18, palette->accent);
  DrawText(title, 76, 99, 38, palette->text);
  DrawText(subtitle, 78, 151, 17, palette->muted);
}

static void draw_home(const Palette *palette) {
  draw_heading("Le jeu d'echecs", "Un plateau, quatre pieces, deux facons de jouer.",
               palette);
  DrawRectangleRounded(make_button(710, 196, 330, 240), 0.12f, 8, palette->panel);
  DrawText("C", 805, 234, 116, palette->accent);
  DrawText("CHESS", 806, 352, 32, palette->text);
  DrawText("ROYALE", 806, 388, 32, palette->accent);

  const Rectangle new_game = make_button(78, 245, 340, 58);
  const Rectangle themes = make_button(78, 318, 340, 58);
  const Rectangle resume = make_button(78, 391, 340, 58);
  const Rectangle exit = make_button(78, 464, 340, 58);
  draw_button(new_game, "Nouvelle partie", palette, true);
  draw_button(themes, "Choisir un theme", palette, false);
  draw_button(resume, "Reprendre la sauvegarde", palette, false);
  draw_button(exit, "Quitter", palette, false);
  DrawText("Chaque joueur dispose d'une tour, d'un cavalier, d'un fou et d'une reine.",
           78, 576, 16, palette->muted);

  if (button_clicked(new_game)) {
    screen = SCREEN_MODE;
    message[0] = '\0';
  } else if (button_clicked(themes)) {
    return_screen = SCREEN_HOME;
    screen = SCREEN_THEMES;
  } else if (button_clicked(resume)) {
    if (chess_load_game(SAVE_PATH, &game)) {
      screen = SCREEN_GAME;
      selected_x = -1;
      selected_y = -1;
      snprintf(message, sizeof(message), "Partie chargee.");
    } else {
      snprintf(message, sizeof(message), "Aucune sauvegarde valide a reprendre.");
    }
  } else if (button_clicked(exit)) {
    SetWindowShouldClose(true);
  }

  if (message[0] != '\0') {
    DrawText(message, 78, 620, 16, palette->accent);
  }
}

static void draw_mode_selection(const Palette *palette) {
  draw_heading("Choisir un mode", "Les blancs commencent dans les deux modes.",
               palette);
  const Rectangle local = make_button(78, 250, 340, 70);
  const Rectangle computer = make_button(78, 342, 340, 70);
  const Rectangle back = make_button(78, 434, 340, 56);
  draw_button(local, "Deux joueurs", palette, true);
  draw_button(computer, "Jouer contre l'ordinateur", palette, false);
  draw_button(back, "Retour", palette, false);
  DrawText("L'ordinateur controle les noirs et choisit un coup legal.",
           78, 535, 16, palette->muted);

  if (button_clicked(local)) {
    chess_init_game(&game, GAME_LOCAL, game.theme);
    selected_x = -1;
    selected_y = -1;
    message[0] = '\0';
    screen = SCREEN_GAME;
  } else if (button_clicked(computer)) {
    chess_init_game(&game, GAME_COMPUTER, game.theme);
    selected_x = -1;
    selected_y = -1;
    message[0] = '\0';
    screen = SCREEN_GAME;
  } else if (button_clicked(back)) {
    screen = SCREEN_HOME;
  }
}

static void draw_theme_selection(const Palette *palette) {
  draw_heading("Personnaliser", "Choisissez l'apparence du plateau et des menus.",
               palette);
  const float card_width = 250.0f;
  const float card_height = 118.0f;
  const float start_x = 78.0f;
  const float gap = 22.0f;

  for (int index = 0; index < THEME_COUNT; index++) {
    const int row = index / 3;
    const int column = index % 3;
    Rectangle card = make_button(start_x + column * (card_width + gap),
                                 230.0f + row * 145.0f,
                                 card_width, card_height);
    const Palette *theme = &palettes[index];
    DrawRectangleRounded(card, 0.12f, 8,
                         index == game.theme ? Fade(theme->accent, 0.22f) : theme->panel);
    DrawRectangleRoundedLinesEx(card, 0.12f, 8, 2.0f,
                                index == game.theme ? theme->accent : palette->muted);
    DrawRectangle((int)card.x + 20, (int)card.y + 22, 34, 34, theme->light_square);
    DrawRectangle((int)card.x + 54, (int)card.y + 22, 34, 34, theme->dark_square);
    DrawText(theme->name, (int)card.x + 105, (int)card.y + 28, 19, palette->text);
    DrawText(index == game.theme ? "Selectionne" : "Cliquer pour choisir",
             (int)card.x + 20, (int)card.y + 76, 14, palette->muted);
    if (button_clicked(card)) {
      game.theme = (Theme)index;
    }
  }

  const Rectangle back = make_button(78, 560, 190, 52);
  draw_button(back, "Retour", palette, false);
  DrawText("Le theme choisi sera inclus dans la prochaine sauvegarde.",
           292, 577, 15, palette->muted);
  if (button_clicked(back)) {
    screen = return_screen;
  }
}

static void draw_piece(int x, int y, Piece piece, const Palette *palette) {
  const int center_x = x + SQUARE_SIZE / 2;
  const int center_y = y + SQUARE_SIZE / 2;
  const bool is_white = piece.color == COLOR_WHITE;
  const Color fill = is_white ? (Color){250, 247, 236, 255}
                              : (Color){32, 37, 49, 255};
  const Color border = is_white ? palette->dark_square : palette->light_square;
  const Color ink = is_white ? palette->background : (Color){250, 247, 236, 255};

  DrawCircle(center_x, center_y, 25, fill);
  DrawCircleLines(center_x, center_y, 25, border);
  const char *symbol = piece_symbol(piece.type);
  DrawText(symbol, center_x - MeasureText(symbol, 28) / 2, center_y - 15, 28, ink);
}

static void draw_board(const Palette *palette) {
  Move legal_moves[CHESS_MAX_MOVES];
  const size_t legal_count =
      selected_x >= 0
          ? chess_list_legal_moves(&game, legal_moves, CHESS_MAX_MOVES)
          : 0;

  for (int row = 0; row < CHESS_BOARD_SIZE; row++) {
    for (int file = 0; file < CHESS_BOARD_SIZE; file++) {
      const int x = BOARD_X + file * SQUARE_SIZE;
      const int y = BOARD_Y + row * SQUARE_SIZE;
      const bool light = (row + file) % 2 == 0;
      DrawRectangle(x, y, SQUARE_SIZE, SQUARE_SIZE,
                    light ? palette->light_square : palette->dark_square);

      if (file == selected_x && row == selected_y) {
        DrawRectangle(x, y, SQUARE_SIZE, SQUARE_SIZE, palette->highlight);
      }

      bool legal_target = false;
      for (size_t index = 0; index < legal_count; index++) {
        if (legal_moves[index].from_x == selected_x &&
            legal_moves[index].from_y == selected_y &&
            legal_moves[index].to_x == file && legal_moves[index].to_y == row) {
          legal_target = true;
          break;
        }
      }
      if (legal_target) {
        const Piece target = game.board[row][file];
        if (target.type == PIECE_EMPTY) {
          DrawCircle(x + SQUARE_SIZE / 2, y + SQUARE_SIZE / 2, 8,
                     Fade(palette->accent, 0.85f));
        } else {
          DrawCircleLines(x + SQUARE_SIZE / 2, y + SQUARE_SIZE / 2, 30,
                          palette->accent);
        }
      }

      const Piece piece = game.board[row][file];
      if (piece.type != PIECE_EMPTY) {
        draw_piece(x, y, piece, palette);
      }
    }
  }

  for (int index = 0; index < CHESS_BOARD_SIZE; index++) {
    char file_label[2] = {(char)('A' + index), '\0'};
    char rank_label[2] = {(char)('8' - index), '\0'};
    DrawText(file_label, BOARD_X + index * SQUARE_SIZE + 31,
             BOARD_Y + CHESS_BOARD_SIZE * SQUARE_SIZE + 7, 13, palette->muted);
    DrawText(rank_label, BOARD_X - 20,
             BOARD_Y + index * SQUARE_SIZE + 27, 13, palette->muted);
  }
}

static void draw_game(const Palette *palette) {
  DrawText("CHESS ROYALE", 54, 40, 19, palette->accent);
  DrawText(game.mode == GAME_LOCAL ? "PARTIE LOCALE" : "CONTRE L'ORDINATEUR",
           54, 72, 16, palette->muted);
  const Rectangle pause = make_button(935, 34, 130, 44);
  draw_button(pause, "Pause", palette, false);
  draw_board(palette);

  const Rectangle panel = make_button(680, 128, 380, 560);
  DrawRectangleRounded(panel, 0.08f, 8, palette->panel);
  DrawText("ETAT DE LA PARTIE", 710, 158, 15, palette->accent);
  DrawLine(710, 190, 1030, 190, Fade(palette->muted, 0.45f));

  if (game.game_over) {
    DrawText("Victoire", 710, 222, 28, palette->accent);
    DrawText(TextFormat("%s remportent la partie", side_name(game.winner)),
             710, 263, 18, palette->text);
  } else {
    DrawText(TextFormat("Aux %s de jouer", side_name(game.current_player)),
             710, 226, 23, palette->text);
    if (game.mode == GAME_COMPUTER) {
      DrawText(game.current_player == COLOR_BLACK ? "Tour de l'ordinateur"
                                                  : "Vous jouez les blancs",
               710, 264, 16, palette->muted);
    } else {
      DrawText("Deux joueurs sur le meme ordinateur", 710, 264, 16, palette->muted);
    }
  }

  DrawText("PIECES RESTANTES", 710, 322, 14, palette->accent);
  DrawText(TextFormat("Blancs     %d / %d", chess_count_pieces(&game, COLOR_WHITE),
                      CHESS_PIECES_PER_SIDE),
           710, 354, 17, palette->text);
  DrawText(TextFormat("Noirs       %d / %d", chess_count_pieces(&game, COLOR_BLACK),
                      CHESS_PIECES_PER_SIDE),
           710, 384, 17, palette->text);

  DrawText("REGLES", 710, 438, 14, palette->accent);
  DrawText("Tour, reine, fou et cavalier.", 710, 468, 16, palette->text);
  DrawText("Les trajectoires bloquees sont interdites.", 710, 494, 14,
           palette->muted);
  DrawText("Capturez toutes les pieces adverses.", 710, 517, 14, palette->muted);
  DrawText(TextFormat("Theme : %s", palettes[game.theme].name),
           710, 566, 14, palette->muted);
  DrawText("Echap : pause", 710, 593, 14, palette->muted);

  if (message[0] != '\0') {
    DrawText(message, 54, 711, 15, palette->accent);
  }
  if (button_clicked(pause)) {
    screen = SCREEN_PAUSE;
    selected_x = -1;
    selected_y = -1;
  }
}

static void handle_board_click(void) {
  if (game.game_over ||
      (game.mode == GAME_COMPUTER && game.current_player == COLOR_BLACK) ||
      !IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    return;
  }

  const Vector2 mouse = GetMousePosition();
  if (mouse.x < BOARD_X || mouse.y < BOARD_Y ||
      mouse.x >= BOARD_X + CHESS_BOARD_SIZE * SQUARE_SIZE ||
      mouse.y >= BOARD_Y + CHESS_BOARD_SIZE * SQUARE_SIZE) {
    selected_x = -1;
    selected_y = -1;
    return;
  }

  const int file = (int)((mouse.x - BOARD_X) / SQUARE_SIZE);
  const int row = (int)((mouse.y - BOARD_Y) / SQUARE_SIZE);
  const Piece clicked = game.board[row][file];
  if (selected_x >= 0) {
    const Move move = {selected_x, selected_y, file, row};
    if (chess_play_move(&game, move)) {
      selected_x = -1;
      selected_y = -1;
      message[0] = '\0';
      return;
    }
  }

  if (clicked.type != PIECE_EMPTY && clicked.color == game.current_player) {
    selected_x = file;
    selected_y = row;
  } else {
    selected_x = -1;
    selected_y = -1;
    snprintf(message, sizeof(message), "Coup illegal : choisissez une destination autorisee.");
  }
}

static void play_computer_turn(void) {
  if (screen != SCREEN_GAME || game.game_over || game.mode != GAME_COMPUTER ||
      game.current_player != COLOR_BLACK) {
    return;
  }

  Move move;
  if (chess_find_ai_move(&game, &move) && chess_play_move(&game, move)) {
    snprintf(message, sizeof(message), "L'ordinateur a joue %s.",
             piece_name(game.board[move.to_y][move.to_x].type));
  } else {
    snprintf(message, sizeof(message), "L'ordinateur n'a trouve aucun coup legal.");
  }
}

static void draw_pause(const Palette *palette) {
  draw_heading("Partie en pause", "Votre progression reste en memoire.",
               palette);
  DrawRectangleRounded(make_button(685, 92, 370, 480), 0.08f, 8, palette->panel);
  const Rectangle resume = make_button(720, 145, 300, 54);
  const Rectangle save = make_button(720, 214, 300, 54);
  const Rectangle load = make_button(720, 283, 300, 54);
  const Rectangle themes = make_button(720, 352, 300, 54);
  const Rectangle home = make_button(720, 421, 300, 54);
  draw_button(resume, "Continuer", palette, true);
  draw_button(save, "Sauvegarder la partie", palette, false);
  draw_button(load, "Charger la sauvegarde", palette, false);
  draw_button(themes, "Changer de theme", palette, false);
  draw_button(home, "Menu principal", palette, false);

  if (message[0] != '\0') {
    DrawText(message, 720, 510, 15, palette->accent);
  }

  if (button_clicked(resume)) {
    screen = SCREEN_GAME;
  } else if (button_clicked(save)) {
    snprintf(message, sizeof(message), "%s",
             chess_save_game(SAVE_PATH, &game)
                 ? "Partie sauvegardee."
                 : "Echec de la sauvegarde.");
  } else if (button_clicked(load)) {
    if (chess_load_game(SAVE_PATH, &game)) {
      screen = SCREEN_GAME;
      selected_x = -1;
      selected_y = -1;
      snprintf(message, sizeof(message), "Sauvegarde chargee.");
    } else {
      snprintf(message, sizeof(message), "Aucune sauvegarde valide a charger.");
    }
  } else if (button_clicked(themes)) {
    return_screen = SCREEN_PAUSE;
    screen = SCREEN_THEMES;
  } else if (button_clicked(home)) {
    screen = SCREEN_HOME;
    message[0] = '\0';
  }
}

int main(void) {
  SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
  InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Chess Royale");
  SetWindowMinSize(WINDOW_WIDTH, WINDOW_HEIGHT);
  SetExitKey(KEY_NULL);
  SetTargetFPS(60);
  chess_init_game(&game, GAME_LOCAL, THEME_ROYAL_BLUE);

  while (!WindowShouldClose()) {
    if (IsKeyPressed(KEY_ESCAPE)) {
      if (screen == SCREEN_GAME) {
        screen = SCREEN_PAUSE;
        selected_x = -1;
        selected_y = -1;
      } else if (screen == SCREEN_PAUSE) {
        screen = SCREEN_GAME;
      } else if (screen == SCREEN_THEMES) {
        screen = return_screen;
      } else if (screen != SCREEN_HOME) {
        screen = SCREEN_HOME;
      }
    }

    if (screen == SCREEN_GAME) {
      handle_board_click();
      play_computer_turn();
    }

    const Palette *palette = &palettes[game.theme];
    BeginDrawing();
    ClearBackground(palette->background);
    switch (screen) {
      case SCREEN_HOME:
        draw_home(palette);
        break;
      case SCREEN_MODE:
        draw_mode_selection(palette);
        break;
      case SCREEN_THEMES:
        draw_theme_selection(palette);
        break;
      case SCREEN_GAME:
        draw_game(palette);
        break;
      case SCREEN_PAUSE:
        draw_pause(palette);
        break;
    }
    EndDrawing();
  }

  CloseWindow();
  return 0;
}
