#include "GameSession.h"

static const int POINTS_PER_BALL = 1; // Nilai satu bola target yang masuk lubang

GameSession::GameSession()
    : phase(SESSION_IDLE), shotInProgress(false),
      ballsRemaining(0), lastShotPocketed(0),
      currentPlayer(0), cueBallScratched(false),
      lastShotResult(SHOT_NONE), result(RESULT_NONE) {} // Sesi baru: belum dimulai

void GameSession::startMatch(const std::string& name1, const std::string& name2, int objectBallCount) {
    players[0].setName(name1); // Mengatur nama pemain 1
    players[1].setName(name2); // Mengatur nama pemain 2
    players[0].reset();        // Mengatur ulang skor dan pukulan pemain 1
    players[1].reset();        // Mengatur ulang skor dan pukulan pemain 2

    ballsRemaining = objectBallCount; // Mencatat jumlah bola target di awal
    lastShotPocketed = 0;             // Belum ada pukulan
    shotInProgress = false;           // Belum ada bola yang bergerak
    currentPlayer = 0;                // Pemain 1 mulai lebih dulu
    cueBallScratched = false;         // Belum ada foul
    lastShotResult = SHOT_NONE;       // Belum ada hasil pukulan
    result = RESULT_NONE;             // Belum ada hasil akhir    
	phase = SESSION_RUNNING;          // Pertandingan berlangsung
}

void GameSession::shotStarted() {
    if (phase != SESSION_RUNNING) return; // Abaikan jika pertandingan tidak berlangsung

    shotInProgress = true;                // Pukulan sedang berjalan
    lastShotResult = SHOT_NONE;           // Menghapus hasil pukulan sebelumnya
    players[currentPlayer].addShot();     // Mencatat pukulan untuk pemain yang sedang giliran
}

void GameSession::cueBallPocketed() {
    if (phase != SESSION_RUNNING) return;
    cueBallScratched = true; // Bola putih masuk lubang: pukulan ini foul
}

void GameSession::shotEnded(int objectBallsLeft) {
    if (phase != SESSION_RUNNING) return;

    lastShotPocketed = ballsRemaining - objectBallsLeft; // Selisih = bola yang masuk pada pukulan ini
    ballsRemaining = objectBallsLeft;                    // Memperbarui sisa bola target
    shotInProgress = false;                              // Pukulan selesai

    // Menentukan hasil pukulan
    if (cueBallScratched)
        lastShotResult = SHOT_FOUL;        // Bola putih masuk lubang
    else if (lastShotPocketed > 0)
        lastShotResult = SHOT_POCKETED;    // Ada bola target yang masuk
    else
        lastShotResult = SHOT_MISSED;      // Tidak ada bola yang masuk
    cueBallScratched = false;              // Menyiapkan pengecekan untuk pukulan berikutnya
    
    // Menambah skor pemain yang menembak (tidak berlaku saat foul)
    if (lastShotResult == SHOT_POCKETED)
        players[currentPlayer].addScore(lastShotPocketed * POINTS_PER_BALL);

    if (ballsRemaining <= 0) {
        phase = SESSION_FINISHED; // Semua bola target habis: pertandingan selesai
        decideResult();           // Menentukan pemenang atau seri
        return;                   // Giliran tidak perlu berganti lagi
    }

    if (lastShotResult != SHOT_POCKETED)
        switchTurn(); // Foul atau tidak ada bola masuk: giliran berganti
}

void GameSession::switchTurn() {
    currentPlayer = 1 - currentPlayer; // Berganti antara pemain 0 dan 1
}

SessionPhase GameSession::getPhase() const { return phase; }
bool GameSession::isFinished() const { return phase == SESSION_FINISHED; }
bool GameSession::isShotInProgress() const { return shotInProgress; }
int GameSession::getBallsRemaining() const { return ballsRemaining; }
int GameSession::getLastShotPocketed() const { return lastShotPocketed; }
ShotResult GameSession::getLastShotResult() const { return lastShotResult; }
int GameSession::getCurrentPlayerIndex() const { return currentPlayer; }

Player& GameSession::getCurrentPlayer() { return players[currentPlayer]; }
const Player& GameSession::getCurrentPlayer() const { return players[currentPlayer]; }

Player& GameSession::getPlayer(int index) {
    if (index < 0 || index > 1) index = 0; // Menjaga agar indeks tetap valid
    return players[index];
}

const Player& GameSession::getPlayer(int index) const {
    if (index < 0 || index > 1) index = 0;
    return players[index];
}

// Aturan Simple Pool: skor lebih tinggi menang, skor sama berarti seri
void GameSession::decideResult() {
    int score1 = players[0].getScore(); // Skor akhir pemain 1
    int score2 = players[1].getScore(); // Skor akhir pemain 2

    if (score1 > score2)
        result = RESULT_PLAYER1_WIN;    // Pemain 1 menang
    else if (score2 > score1)
        result = RESULT_PLAYER2_WIN;    // Pemain 2 menang
    else
        result = RESULT_DRAW;           // Skor sama: seri
}

MatchResult GameSession::getResult() const { return result; }

int GameSession::getWinnerIndex() const {
    if (result == RESULT_PLAYER1_WIN) return 0; // Pemain 1 menang
    if (result == RESULT_PLAYER2_WIN) return 1; // Pemain 2 menang
    return -1;                                  // Seri atau belum selesai
}
