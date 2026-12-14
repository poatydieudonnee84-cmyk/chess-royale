"use strict";

const BOARD_SIZE = 8;
const INITIAL_PIECES = 4;
const SAVE_KEY = "chess-royale-save-v1";
const THEME_KEY = "chess-royale-theme-v1";
const VALID_THEMES = ["royal-blue", "emerald", "classic", "lavender", "black-edition"];
const PIECE_NAMES = { rook: "tour", queen: "reine", bishop: "fou", knight: "cavalier" };
const PIECE_SYMBOLS = { rook: "T", queen: "D", bishop: "F", knight: "C" };
const PIECE_VALUES = { rook: 5, queen: 9, bishop: 3, knight: 3 };
const SIDES = ["white", "black"];

let currentScreen = "home";
let returnScreen = "home";
let selectedSquare = null;
let feedback = "";
let game = createGame("local", readSavedTheme());

function createGame(mode, theme) {
  const board = Array.from({ length: BOARD_SIZE }, () => Array(BOARD_SIZE).fill(null));
  const backRank = ["rook", "knight", "bishop", "queen"];
  backRank.forEach((type, file) => {
    board[0][file] = { type, color: "black" };
    board[BOARD_SIZE - 1][file] = { type, color: "white" };
  });
  return { board, turn: "white", mode, theme, over: false, winner: null };
}

function readSavedTheme() {
  try {
    const stored = localStorage.getItem(THEME_KEY);
    return VALID_THEMES.includes(stored) ? stored : "royal-blue";
  } catch {
    return "royal-blue";
  }
}

function inBounds(file, rank) {
  return file >= 0 && file < BOARD_SIZE && rank >= 0 && rank < BOARD_SIZE;
}

function otherSide(side) {
  return side === "white" ? "black" : "white";
}

function isPathClear(move) {
  const dx = move.toFile - move.fromFile;
  const dy = move.toRank - move.fromRank;
  const stepX = Math.sign(dx);
  const stepY = Math.sign(dy);
  let file = move.fromFile + stepX;
  let rank = move.fromRank + stepY;
  while (file !== move.toFile || rank !== move.toRank) {
    if (game.board[rank][file] !== null) return false;
    file += stepX;
    rank += stepY;
  }
  return true;
}

function isLegalMove(move) {
  if (game.over || !inBounds(move.fromFile, move.fromRank) ||
      !inBounds(move.toFile, move.toRank) ||
      (move.fromFile === move.toFile && move.fromRank === move.toRank)) {
    return false;
  }

  const piece = game.board[move.fromRank][move.fromFile];
  const target = game.board[move.toRank][move.toFile];
  if (!piece || piece.color !== game.turn || (target && target.color === piece.color)) {
    return false;
  }

  const dx = move.toFile - move.fromFile;
  const dy = move.toRank - move.fromRank;
  const absX = Math.abs(dx);
  const absY = Math.abs(dy);
  let followsRule = false;
  let needsClearPath = false;

  switch (piece.type) {
    case "rook":
      followsRule = (dx === 0) !== (dy === 0);
      needsClearPath = followsRule;
      break;
    case "bishop":
      followsRule = absX === absY;
      needsClearPath = followsRule;
      break;
    case "queen":
      followsRule = ((dx === 0) !== (dy === 0)) || absX === absY;
      needsClearPath = followsRule;
      break;
    case "knight":
      followsRule = (absX === 1 && absY === 2) || (absX === 2 && absY === 1);
      break;
    default:
      return false;
  }

  return followsRule && (!needsClearPath || isPathClear(move));
}

function legalMovesFrom(file, rank) {
  const moves = [];
  for (let toRank = 0; toRank < BOARD_SIZE; toRank++) {
    for (let toFile = 0; toFile < BOARD_SIZE; toFile++) {
      const move = { fromFile: file, fromRank: rank, toFile, toRank };
      if (isLegalMove(move)) moves.push(move);
    }
  }
  return moves;
}

function allLegalMoves() {
  const moves = [];
  for (let rank = 0; rank < BOARD_SIZE; rank++) {
    for (let file = 0; file < BOARD_SIZE; file++) {
      const piece = game.board[rank][file];
      if (piece?.color === game.turn) moves.push(...legalMovesFrom(file, rank));
    }
  }
  return moves;
}

function countPieces(side) {
  return game.board.flat().filter((piece) => piece?.color === side).length;
}

function playMove(move) {
  if (!isLegalMove(move)) return false;
  const piece = game.board[move.fromRank][move.fromFile];
  game.board[move.toRank][move.toFile] = piece;
  game.board[move.fromRank][move.fromFile] = null;
  const opponent = otherSide(piece.color);
  if (countPieces(opponent) === 0) {
    game.over = true;
    game.winner = piece.color;
  } else {
    game.turn = opponent;
  }
  return true;
}

function playComputerTurn() {
  if (game.over || game.mode !== "computer" || game.turn !== "black") return;
  const moves = allLegalMoves();
  if (moves.length === 0) {
    feedback = "L'ordinateur n'a aucun coup légal.";
    return;
  }
  moves.sort((left, right) => {
    const leftTarget = game.board[left.toRank][left.toFile];
    const rightTarget = game.board[right.toRank][right.toFile];
    return (PIECE_VALUES[rightTarget?.type] || 0) - (PIECE_VALUES[leftTarget?.type] || 0);
  });
  const move = moves[0];
  const movingPiece = game.board[move.fromRank][move.fromFile];
  playMove(move);
  feedback = `L'ordinateur joue ${PIECE_NAMES[movingPiece.type]}.`;
}

function isValidSavedGame(candidate) {
  if (!candidate || !Array.isArray(candidate.board) || candidate.board.length !== BOARD_SIZE ||
      !SIDES.includes(candidate.turn) || !["local", "computer"].includes(candidate.mode) ||
      !VALID_THEMES.includes(candidate.theme) || typeof candidate.over !== "boolean" ||
      (candidate.winner !== null && !SIDES.includes(candidate.winner))) {
    return false;
  }

  const seen = { white: new Set(), black: new Set() };
  const counts = { white: 0, black: 0 };
  for (const row of candidate.board) {
    if (!Array.isArray(row) || row.length !== BOARD_SIZE) return false;
    for (const piece of row) {
      if (piece === null) continue;
      if (!piece || !Object.hasOwn(PIECE_NAMES, piece.type) || !SIDES.includes(piece.color) ||
          seen[piece.color].has(piece.type)) {
        return false;
      }
      seen[piece.color].add(piece.type);
      counts[piece.color]++;
    }
  }
  if (counts.white > INITIAL_PIECES || counts.black > INITIAL_PIECES) return false;
  if (candidate.over) {
    return candidate.winner !== null && counts[candidate.winner] > 0 &&
      counts[otherSide(candidate.winner)] === 0;
  }
  return candidate.winner === null && counts.white > 0 && counts.black > 0;
}

function saveGame() {
  try {
    localStorage.setItem(SAVE_KEY, JSON.stringify(game));
    feedback = "Partie sauvegardée sur cet appareil.";
  } catch {
    feedback = "Impossible d'enregistrer : le stockage du navigateur est indisponible.";
  }
  render();
}

function loadGame() {
  let raw;
  try {
    raw = localStorage.getItem(SAVE_KEY);
  } catch {
    feedback = "Impossible d'accéder au stockage de ce navigateur.";
    render();
    return false;
  }
  if (raw === null) {
    feedback = "Aucune sauvegarde trouvée sur cet appareil.";
    render();
    return false;
  }

  try {
    const candidate = JSON.parse(raw);
    if (!isValidSavedGame(candidate)) throw new Error("invalid save");
    game = candidate;
    selectedSquare = null;
    feedback = "Sauvegarde chargée.";
    currentScreen = "game";
    closePause();
    render();
    return true;
  } catch {
    feedback = "La sauvegarde est invalide et n'a pas été chargée.";
    render();
    return false;
  }
}

function setTheme(theme) {
  if (!VALID_THEMES.includes(theme)) return;
  game.theme = theme;
  document.body.dataset.theme = theme;
  try {
    localStorage.setItem(THEME_KEY, theme);
    feedback = "Thème appliqué.";
  } catch {
    feedback = "Thème appliqué pour cette session, mais impossible de le mémoriser.";
  }
  render();
}

function showScreen(name) {
  currentScreen = name;
  document.querySelectorAll("[data-screen]").forEach((section) => {
    section.hidden = section.dataset.screen !== name;
  });
}

function openPause() {
  document.querySelector("[data-pause]").hidden = false;
  document.querySelector('[data-action="resume"]').focus();
}

function closePause() {
  document.querySelector("[data-pause]").hidden = true;
}

function renderBoard() {
  const boardElement = document.querySelector("[data-board]");
  const legalMoves = selectedSquare ? legalMovesFrom(selectedSquare.file, selectedSquare.rank) : [];
  const fragment = document.createDocumentFragment();

  for (let rank = 0; rank < BOARD_SIZE; rank++) {
    for (let file = 0; file < BOARD_SIZE; file++) {
      const square = document.createElement("button");
      square.type = "button";
      square.className = `square ${(rank + file) % 2 === 0 ? "light" : "dark"}`;
      square.dataset.action = "square";
      square.dataset.file = String(file);
      square.dataset.rank = String(rank);
      square.setAttribute("role", "gridcell");
      const piece = game.board[rank][file];
      const selected = selectedSquare?.file === file && selectedSquare?.rank === rank;
      const legal = legalMoves.some((move) => move.toFile === file && move.toRank === rank);
      if (selected) {
        square.classList.add("selected");
        square.setAttribute("aria-pressed", "true");
      } else {
        square.setAttribute("aria-pressed", "false");
      }
      if (legal) square.classList.add(piece ? "capture" : "legal");
      const coordinate = `${"ABCDEFGH"[file]}${8 - rank}`;
      square.setAttribute("aria-label", piece
        ? `${coordinate}, ${piece.color === "white" ? "blanc" : "noir"}, ${PIECE_NAMES[piece.type]}`
        : `${coordinate}, vide${legal ? ", coup légal" : ""}`);
      square.disabled = game.over || (game.mode === "computer" && game.turn === "black");
      if (piece) {
        const token = document.createElement("span");
        token.className = `piece ${piece.color}`;
        token.textContent = PIECE_SYMBOLS[piece.type];
        token.setAttribute("aria-hidden", "true");
        square.append(token);
      }
      fragment.append(square);
    }
  }
  boardElement.replaceChildren(fragment);
}

function renderGameInfo() {
  const turn = document.querySelector("[data-turn]");
  const note = document.querySelector("[data-turn-note]");
  if (game.over) {
    turn.textContent = `Victoire des ${game.winner === "white" ? "blancs" : "noirs"} !`;
    note.textContent = "Toutes les pièces adverses ont été capturées.";
  } else {
    turn.textContent = `Aux ${game.turn === "white" ? "blancs" : "noirs"} de jouer`;
    note.textContent = game.mode === "computer"
      ? (game.turn === "black" ? "Tour de l'ordinateur." : "Tu joues les blancs.")
      : "Clique une pièce, puis une case légale.";
  }
  document.querySelector("[data-white-count]").textContent = `${countPieces("white")} / ${INITIAL_PIECES}`;
  document.querySelector("[data-black-count]").textContent = `${countPieces("black")} / ${INITIAL_PIECES}`;
  document.querySelector("[data-mode-label]").textContent =
    game.mode === "local" ? "PARTIE LOCALE" : "CONTRE L'ORDINATEUR";
}

function render() {
  document.body.dataset.theme = game.theme;
  document.querySelectorAll("[data-screen]").forEach((section) => {
    section.hidden = section.dataset.screen !== currentScreen;
  });
  document.querySelectorAll("[data-theme-choice]").forEach((button) => {
    button.setAttribute("aria-pressed", String(button.dataset.themeChoice === game.theme));
  });
  document.querySelectorAll("[data-feedback]").forEach((node) => {
    node.textContent = feedback;
  });
  renderBoard();
  renderGameInfo();
}

function handleSquareClick(button) {
  if (game.over || (game.mode === "computer" && game.turn === "black")) return;
  const file = Number(button.dataset.file);
  const rank = Number(button.dataset.rank);
  const clicked = game.board[rank][file];

  if (selectedSquare) {
    const move = {
      fromFile: selectedSquare.file,
      fromRank: selectedSquare.rank,
      toFile: file,
      toRank: rank
    };
    if (playMove(move)) {
      selectedSquare = null;
      feedback = "";
      playComputerTurn();
      render();
      return;
    }
  }

  if (clicked?.color === game.turn) {
    selectedSquare = { file, rank };
    feedback = "";
  } else {
    selectedSquare = null;
    feedback = "Coup illégal : choisis une case surlignée.";
  }
  render();
}

document.addEventListener("click", (event) => {
  const button = event.target.closest("button[data-action], a[data-action]");
  if (!button) return;

  switch (button.dataset.action) {
    case "home":
      closePause();
      selectedSquare = null;
      showScreen("home");
      break;
    case "new-game":
      feedback = "";
      showScreen("mode");
      break;
    case "start-mode":
      game = createGame(button.dataset.mode, game.theme);
      selectedSquare = null;
      feedback = "";
      closePause();
      showScreen("game");
      break;
    case "open-themes":
      returnScreen = currentScreen;
      closePause();
      showScreen("themes");
      break;
    case "theme":
      setTheme(button.dataset.themeChoice);
      break;
    case "back":
      showScreen(returnScreen);
      break;
    case "square":
      handleSquareClick(button);
      break;
    case "pause":
      openPause();
      break;
    case "resume":
      closePause();
      showScreen("game");
      break;
    case "save-game":
      saveGame();
      break;
    case "load-game":
      loadGame();
      break;
  }
});

document.addEventListener("keydown", (event) => {
  if (event.key !== "Escape") return;
  if (!document.querySelector("[data-pause]").hidden) {
    closePause();
    showScreen("game");
    return;
  }
  if (currentScreen === "game" && !game.over) {
    selectedSquare = null;
    render();
    openPause();
  } else if (currentScreen === "themes") {
    showScreen(returnScreen);
  } else if (currentScreen === "mode") {
    showScreen("home");
  }
});

render();
