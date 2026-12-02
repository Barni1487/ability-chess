// ABILITY CHESS — шахматная логика.
// Участник 1: правила, генерация ходов, шах/мат/пат и оценка позиции.
// В этом файле я реализовал работу шахматных правил отдельно от графики:
// хранение и изменение позиции, поиск возможных ходов, проверку шаха,
// определение легальных ходов и простую оценку позиции для компьютера.
#include "chess_logic.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <utility>
using namespace std;

// Эти функции переводят номер клетки в координаты строки и столбца.
int fileOf(int s) { return s % 8; }
int rankOf(int s) { return s / 8; }
bool inside(int r, int f) { return r >= 0 && r < 8 && f >= 0 && f < 8; }
int sq(int r, int f) { return r * 8 + f; }
bool isWhite(char p) { return p >= 'A' && p <= 'Z'; }
bool isPiece(char p) { return p != '.'; }
char lowerPiece(char p) { return static_cast<char>(tolower(static_cast<unsigned char>(p))); }
bool hasOnlyKing(const State& s, bool white) {
    bool foundKing = false;
    for (char piece : s.b) {
        if (!isPiece(piece) || isWhite(piece) != white) continue;
        if (lowerPiece(piece) != 'k') return false;
        foundKing = true;
    }
    return foundKing;
}
string squareName(int s) {
    string x = "a1";
    x[0] = char('a' + fileOf(s));
    x[1] = char('8' - rankOf(s));
    return x;
}
// Материальная ценность фигур используется при оценке позиции.
int value(char p) {
    switch (lowerPiece(p)) {
    case 'p': return 100; case 'n': case 'b': return 300;
    case 'r': return 500; case 'q': return 900; case 'k': return 20000;
    }
    return 0;
}
// Создаю стандартную начальную расстановку шахматных фигур.
State initialState() {
    State s;
    const string rows[8] = {
        "rnbqkbnr", "pppppppp", "........", "........",
        "........", "........", "PPPPPPPP", "RNBQKBNR"
    };
    for (int r = 0;r < 8;r++) for (int f = 0;f < 8;f++) s.b[sq(r, f)] = rows[r][f];
    return s;
}
int kingSquare(const State& s, bool white) {
    char k = white ? 'K' : 'k';
    for (int i = 0;i < 64;i++) if (s.b[i] == k) return i;
    return -1;
}
// Проверяю, атакует ли указанная сторона выбранную клетку.
bool attacked(const State& s, int target, bool byWhite) {
    int tr = rankOf(target), tf = fileOf(target);
    int pawnSourceR = tr + (byWhite ? 1 : -1);
    for (int df : {-1, 1}) {
        int f = tf + df;
        if (inside(pawnSourceR, f) && s.b[sq(pawnSourceR, f)] == (byWhite ? 'P' : 'p')) return true;
    }
    const int knr[8] = { -2,-2,-1,-1,1,1,2,2 }, knf[8] = { -1,1,-2,2,-2,2,-1,1 };
    for (int i = 0;i < 8;i++) {
        int r = tr + knr[i], f = tf + knf[i];
        if (inside(r, f) && s.b[sq(r, f)] == (byWhite ? 'N' : 'n')) return true;
    }
    for (int dr = -1;dr <= 1;dr++) for (int df = -1;df <= 1;df++) {
        if (!dr && !df) continue;
        int r = tr + dr, f = tf + df;
        if (inside(r, f) && s.b[sq(r, f)] == (byWhite ? 'K' : 'k')) return true;
    }
    const int dirs[8][2] = { {-1,0},{1,0},{0,-1},{0,1},{-1,-1},{-1,1},{1,-1},{1,1} };
    for (int d = 0;d < 8;d++) {
        int r = tr + dirs[d][0], f = tf + dirs[d][1], distance = 1;
        while (inside(r, f)) {
            char p = s.b[sq(r, f)];
            if (isPiece(p)) {
                if (isWhite(p) == byWhite) {
                    char t = lowerPiece(p);
                    if (t == 'q' || (distance == 1 && t == 'k') ||
                        (d < 4 && t == 'r') || (d >= 4 && t == 'b')) return true;
                }
                break;
            }
            r += dirs[d][0]; f += dirs[d][1]; distance++;
        }
    }
    return false;
}
bool inCheck(const State& s, bool white) {
    int k = kingSquare(s, white);
    return k >= 0 && attacked(s, k, !white);
}
// Создаю новое состояние после хода, учитывая рокировку, взятие на проходе и превращение пешки.
State makeMove(const State& s, const Move& m) {
    State n = s;
    char p = n.b[m.from], captured = n.b[m.to];
    n.b[m.from] = '.';
    if (m.enPassant) n.b[m.to + (s.white ? 8 : -8)] = '.';
    n.b[m.to] = m.promotion ? (s.white ? char(toupper(m.promotion)) : m.promotion) : p;
    if (m.castle) {
        if (m.to > m.from) {
            int rookFrom = s.white ? sq(7, 7) : sq(0, 7);
            int rookTo = m.to - 1; n.b[rookTo] = n.b[rookFrom]; n.b[rookFrom] = '.';
        }
        else {
            int rookFrom = s.white ? sq(7, 0) : sq(0, 0);
            int rookTo = m.to + 1; n.b[rookTo] = n.b[rookFrom]; n.b[rookFrom] = '.';
        }
    }
    if (p == 'K') n.wk = n.wq = false;
    if (p == 'k') n.bk = n.bq = false;
    if (m.from == sq(7, 7) || m.to == sq(7, 7)) n.wk = false;
    if (m.from == sq(7, 0) || m.to == sq(7, 0)) n.wq = false;
    if (m.from == sq(0, 7) || m.to == sq(0, 7)) n.bk = false;
    if (m.from == sq(0, 0) || m.to == sq(0, 0)) n.bq = false;
    n.ep = -1;
    if (lowerPiece(p) == 'p' && abs(rankOf(m.to) - rankOf(m.from)) == 2)
        n.ep = (m.from + m.to) / 2;
    n.half = (lowerPiece(p) == 'p' || isPiece(captured) || m.enPassant) ? 0 : s.half + 1;
    if (!s.white) n.full++;
    n.white = !s.white;
    return n;
}
// Генерирую возможные по движению фигур ходы; окончательная проверка выполняется ниже.
vector<Move> pseudoMoves(const State& s) {
    vector<Move> out;
    auto add = [&](int from, int to, bool ep = false, bool castle = false) {
        char p = s.b[from];
        if (lowerPiece(p) == 'p' && (rankOf(to) == 0 || rankOf(to) == 7)) {
            for (char q : {'q', 'r', 'b', 'n'}) out.push_back({ from,to,q,ep,castle });
        }
        else out.push_back({ from,to,0,ep,castle });
        };
    for (int from = 0;from < 64;from++) {
        char p = s.b[from]; if (!isPiece(p) || isWhite(p) != s.white) continue;
        int r = rankOf(from), f = fileOf(from); char t = lowerPiece(p);
        if (t == 'p') {
            int dir = s.white ? -1 : 1, start = s.white ? 6 : 1, nr = r + dir;
            if (inside(nr, f) && s.b[sq(nr, f)] == '.') {
                add(from, sq(nr, f));
                if (r == start && s.b[sq(r + 2 * dir, f)] == '.') add(from, sq(r + 2 * dir, f));
            }
            for (int df : {-1, 1}) {
                int nf = f + df;
                if (!inside(nr, nf)) continue;
                int to = sq(nr, nf);
                if (isPiece(s.b[to]) && isWhite(s.b[to]) != s.white) add(from, to);
                else if (to == s.ep) add(from, to, true);
            }
        }
        else if (t == 'n') {
            const int dr[8] = { -2,-2,-1,-1,1,1,2,2 }, df[8] = { -1,1,-2,2,-2,2,-1,1 };
            for (int i = 0;i < 8;i++) { int nr = r + dr[i], nf = f + df[i]; if (inside(nr, nf)) { int to = sq(nr, nf);if (!isPiece(s.b[to]) || isWhite(s.b[to]) != s.white)add(from, to); } }
        }
        else {
            vector<pair<int, int>> ds;
            if (t == 'b' || t == 'q') for (int dr : {-1, 1}) for (int df : {-1, 1}) ds.push_back({ dr,df });
            if (t == 'r' || t == 'q') { ds.push_back({ -1,0 });ds.push_back({ 1,0 });ds.push_back({ 0,-1 });ds.push_back({ 0,1 }); }
            if (t == 'k') for (int dr = -1;dr <= 1;dr++) for (int df = -1;df <= 1;df++) if (dr || df) ds.push_back({ dr,df });
            for (auto [dr, df] : ds) {
                int nr = r + dr, nf = f + df;
                while (inside(nr, nf)) {
                    int to = sq(nr, nf);
                    if (!isPiece(s.b[to])) add(from, to);
                    else { if (isWhite(s.b[to]) != s.white)add(from, to);break; }
                    if (t == 'k') break;
                    nr += dr;nf += df;
                }
            }
            if (t == 'k' && !inCheck(s, s.white)) {
                if (s.white && from == sq(7, 4)) {
                    if (s.wk && s.b[sq(7, 5)] == '.' && s.b[sq(7, 6)] == '.' && s.b[sq(7, 7)] == 'R' &&
                        !attacked(s, sq(7, 5), false) && !attacked(s, sq(7, 6), false)) add(from, sq(7, 6), false, true);
                    if (s.wq && s.b[sq(7, 1)] == '.' && s.b[sq(7, 2)] == '.' && s.b[sq(7, 3)] == '.' && s.b[sq(7, 0)] == 'R' &&
                        !attacked(s, sq(7, 3), false) && !attacked(s, sq(7, 2), false)) add(from, sq(7, 2), false, true);
                }
                if (!s.white && from == sq(0, 4)) {
                    if (s.bk && s.b[sq(0, 5)] == '.' && s.b[sq(0, 6)] == '.' && s.b[sq(0, 7)] == 'r' &&
                        !attacked(s, sq(0, 5), true) && !attacked(s, sq(0, 6), true)) add(from, sq(0, 6), false, true);
                    if (s.bq && s.b[sq(0, 1)] == '.' && s.b[sq(0, 2)] == '.' && s.b[sq(0, 3)] == '.' && s.b[sq(0, 0)] == 'r' &&
                        !attacked(s, sq(0, 3), true) && !attacked(s, sq(0, 2), true)) add(from, sq(0, 2), false, true);
                }
            }
        }
    }
    return out;
}
// Оставляю только те ходы, после которых собственный король не остаётся под шахом.
vector<Move> legalMoves(const State& s) {
    vector<Move> result;
    for (const Move& m : pseudoMoves(s)) {
        State n = makeMove(s, m);
        if (!inCheck(n, s.white)) result.push_back(m);
    }
    return result;
}
string moveText(const Move& m) {
    string x = squareName(m.from) + "-" + squareName(m.to);
    if (m.promotion) { x += "="; x += char(toupper(m.promotion)); }
    return x;
}
int materialScore(const State& s) {
    int score = 0;
    for (char p : s.b) if (isPiece(p)) score += (isWhite(p) ? 1 : -1) * value(p);
    return score;
}
// Оцениваю позицию по стоимости фигур и небольшому бонусу за контроль центра.
int evaluate(const State& s) {
    int score = materialScore(s);
    // Небольшой бонус за развитие и центральные поля.
    for (int i = 0;i < 64;i++) if (isPiece(s.b[i])) {
        char p = lowerPiece(s.b[i]); int center = 3 - (abs(3 - fileOf(i)) + abs(3 - rankOf(i))) / 2;
        if (p == 'n' || p == 'b') score += (isWhite(s.b[i]) ? 1 : -1) * center * 5;
    }
    return s.white ? score : -score;
}
// Рекурсивный поиск minimax с альфа-бета отсечением для выбора хода компьютером.
int minimax(const State& s, int depth, int alpha, int beta) {
    auto moves = legalMoves(s);
    if (moves.empty()) return inCheck(s, s.white) ? -100000 - depth : 0;
    if (depth == 0) return evaluate(s);
    int best = -1000000;
    for (const Move& m : moves) {
        int score = -minimax(makeMove(s, m), depth - 1, -beta, -alpha);
        best = max(best, score); alpha = max(alpha, score);
        if (alpha >= beta) break;
    }
    return best;
}
// Выбираю лучший найденный ход компьютера на основе оценки будущих позиций.
Move chooseComputerMove(const State& s) {
    auto moves = legalMoves(s); Move best = moves.front(); int bestScore = -1000000;
    for (const Move& m : moves) {
        int score = -minimax(makeMove(s, m), 2, -1000000, 1000000);
        if (score > bestScore) { bestScore = score;best = m; }
    }
    return best;
}
string pieceName(char p) {
    switch (lowerPiece(p)) {
    case 'p': return "пешка"; case 'n': return "конь"; case 'b': return "слон";
    case 'r': return "ладья"; case 'q': return "ферзь"; case 'k': return "король";
    }
    return "";
}



// Проверяю, использовала ли выбранная сторона эту способность раньше в партии.
bool abilityAvailable(const AbilityStatus& a, bool white, Ability ability) {
    int i = static_cast<int>(ability);
    return i >= 0 && i < 4 && !(white ? a.whiteUsed[i] : a.blackUsed[i]);
}
static void markAbilityUsed(AbilityStatus& a, bool white, Ability ability) {
    int i = static_cast<int>(ability);
    if (white) a.whiteUsed[i] = true; else a.blackUsed[i] = true;
}
// Способность пешки «Окопаться»: отмечаю пешку как защищённую на один ход.
bool useDigIn(State& state, AbilityStatus& a, int square) {
    if (square < 0 || square >= 64 || !isPiece(state.b[square]) || lowerPiece(state.b[square]) != 'p' || isWhite(state.b[square]) != state.white || !abilityAvailable(a,state.white,Ability::DigIn)) return false;
    a.protectedSquare = square; a.protectedWhite = state.white; a.protectedTurns = 1; markAbilityUsed(a,state.white,Ability::DigIn); return true;
}
// Способность ладьи «Осадный залп»: проверяю цель по прямой через одну клетку;
// при успешном применении ладья и фигура противника удаляются с доски.
bool useSiegeShot(State& state, AbilityStatus& a, int rookSquare, int targetSquare) {
    if (rookSquare < 0 || rookSquare >= 64 || targetSquare < 0 || targetSquare >= 64 || !abilityAvailable(a,state.white,Ability::SiegeShot)) return false;
    if (lowerPiece(state.b[rookSquare]) != 'r' || isWhite(state.b[rookSquare]) != state.white || !isPiece(state.b[targetSquare]) || isWhite(state.b[targetSquare]) == state.white) return false;
    int dr = rankOf(targetSquare)-rankOf(rookSquare), df = fileOf(targetSquare)-fileOf(rookSquare);
    if (!((dr==0 && abs(df)==2) || (df==0 && abs(dr)==2))) return false;
    int mid = sq(rankOf(rookSquare)+((dr>0)-(dr<0)), fileOf(rookSquare)+((df>0)-(df<0)));
    if (isPiece(state.b[mid])) return false;
    state.b[rookSquare]='.'; state.b[targetSquare]='.'; markAbilityUsed(a,state.white,Ability::SiegeShot); state.white=!state.white; return true;
}
// Способность слона «Телепорт»: меняю местами слона и выбранную свою фигуру.
bool useTeleport(State& state, AbilityStatus& a, int bishopSquare, int allySquare) {
    if (bishopSquare < 0 || bishopSquare >= 64 || allySquare < 0 || allySquare >= 64 || !abilityAvailable(a,state.white,Ability::Teleport)) return false;
    if (lowerPiece(state.b[bishopSquare])!='b' || isWhite(state.b[bishopSquare])!=state.white || !isPiece(state.b[allySquare]) || isWhite(state.b[allySquare])!=state.white || bishopSquare==allySquare) return false;
    swap(state.b[bishopSquare],state.b[allySquare]); markAbilityUsed(a,state.white,Ability::Teleport); state.white=!state.white; return true;
}
// Способность короля «Призыв знамени»: если своего ферзя уже нет,
// превращаю одну свою пешку в ферзя.
bool useBannerCall(State& state, AbilityStatus& a, int kingSq) {
    if (kingSq < 0 || kingSq >= 64 || !abilityAvailable(a,state.white,Ability::BannerCall) || state.b[kingSq] != (state.white?'K':'k')) return false;
    char pawn=state.white?'P':'p', queen=state.white?'Q':'q'; int pawnSq=-1;
    for(int i=0;i<64;i++) if(state.b[i]==pawn) { pawnSq=i; break; }
    if(pawnSq<0) return false;
    for(char p:state.b) if(p==(state.white?'Q':'q')) return false;
    state.b[pawnSq]=queen; markAbilityUsed(a,state.white,Ability::BannerCall); state.white=!state.white; return true;
}
