#pragma once
// Участник 3: общие структуры и связь модулей.
// В этом заголовочном файле я описал типы данных и объявления функций,
// которые нужны графическому интерфейсу и шахматной логике. Здесь находятся
// только объявления; реализация функций написана в chess_logic.cpp.
#include <array>
#include <string>
#include <vector>

// Описание одного хода: начальная и конечная клетки, превращение пешки и специальные признаки.
struct Move {
    int from = -1, to = -1;
    char promotion = 0;
    bool enPassant = false, castle = false;
    bool operator==(const Move& o) const { return from == o.from && to == o.to && promotion == o.promotion && enPassant == o.enPassant && castle == o.castle; }
};
// Состояние партии: расположение фигур, очередь хода, права на рокировку и счётчики.
struct State {
    std::array<char, 64> b{};
    bool white = true;
    bool wk = true, wq = true, bk = true, bq = true;
    int ep = -1, half = 0, full = 1;
};
int fileOf(int s); int rankOf(int s); bool inside(int r,int f); int sq(int r,int f);
bool isWhite(char p); bool isPiece(char p); char lowerPiece(char p);
bool hasOnlyKing(const State& s,bool white); std::string squareName(int s); int value(char p);
State initialState(); int kingSquare(const State& s,bool white); bool attacked(const State& s,int target,bool byWhite); bool inCheck(const State& s,bool white);
State makeMove(const State& s,const Move& m); std::vector<Move> pseudoMoves(const State& s); std::vector<Move> legalMoves(const State& s);
std::string moveText(const Move& m); int materialScore(const State& s); int evaluate(const State& s); int minimax(const State& s,int depth,int alpha,int beta); Move chooseComputerMove(const State& s); std::string pieceName(char p);

// Объявления функций шахматной логики и поиска ходов.

// Система четырёх способностей из текущего задания: пешка, ладья, слон и король.
// Здесь хранятся отметки об использовании способностей и временная защита пешки.
enum class Ability { DigIn, SiegeShot, Teleport, BannerCall };
struct AbilityStatus { bool whiteUsed[4]{}; bool blackUsed[4]{}; int protectedSquare = -1; bool protectedWhite = true; int protectedTurns = 0; };
bool abilityAvailable(const AbilityStatus& a, bool white, Ability ability);
bool useDigIn(State& state, AbilityStatus& a, int square);
bool useSiegeShot(State& state, AbilityStatus& a, int rookSquare, int targetSquare);
bool useTeleport(State& state, AbilityStatus& a, int bishopSquare, int allySquare);
bool useBannerCall(State& state, AbilityStatus& a, int kingSquare);
