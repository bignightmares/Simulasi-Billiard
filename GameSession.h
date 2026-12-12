#ifndef GAMESESSION_H
#define GAMESESSION_H

#include <string>
#include "Player.h"

// Tahap pertandingan
enum SessionPhase { SESSION_IDLE, SESSION_RUNNING, SESSION_FINISHED };

// Hasil pukulan terakhir
enum ShotResult { SHOT_NONE, SHOT_POCKETED, SHOT_MISSED, SHOT_FOUL };

// Hasil akhir pertandingan
enum MatchResult { RESULT_NONE, RESULT_PLAYER1_WIN, RESULT_PLAYER2_WIN, RESULT_DRAW };

class GameSession {
private:
    Player players[2];        // Menyimpan kedua pemain pertandingan
    SessionPhase phase;       // Tahap pertandingan saat ini
    bool shotInProgress;      // true saat bola masih bergerak setelah pukulan
    int ballsRemaining;       // Jumlah bola target yang masih ada di meja
    int lastShotPocketed;     // Jumlah bola target yang masuk pada pukulan terakhir
    int currentPlayer;        // Pemain yang sedang giliran (0 atau 1)
    bool cueBallScratched;    // true jika bola putih masuk lubang pada pukulan ini
    ShotResult lastShotResult; // Hasil pukulan terakhir
    MatchResult result;        // Hasil akhir pertandingan

    void switchTurn();        // Mengganti giliran ke pemain lainnya
    void decideResult();      // Menentukan pemenang atau seri berdasarkan skor

public:
    GameSession(); // Membuat sesi yang belum dimulai

    void startMatch(const std::string& name1, const std::string& name2, int objectBallCount); // Memulai pertandingan baru
    void shotStarted();                  // Mencatat bahwa pukulan dimulai
    void cueBallPocketed();              // Mencatat bahwa bola putih masuk lubang (foul)
    void shotEnded(int objectBallsLeft); // Mencatat bahwa pukulan selesai dan menentukan giliran

    SessionPhase getPhase() const;       // Mengambil tahap pertandingan
    bool isFinished() const;             // true jika pertandingan sudah selesai
    bool isShotInProgress() const;       // true jika ada pukulan yang sedang berjalan
    int getBallsRemaining() const;       // Mengambil sisa bola target di meja
    int getLastShotPocketed() const;     // Mengambil jumlah bola masuk pada pukulan terakhir
    ShotResult getLastShotResult() const; // Mengambil hasil pukulan terakhir
    MatchResult getResult() const;        // Mengambil hasil akhir pertandingan
    int getWinnerIndex() const;           // Nomor pemenang (0 atau 1), atau -1 jika seri / belum selesai

    int getCurrentPlayerIndex() const;         // Mengambil nomor pemain yang sedang giliran
    Player& getCurrentPlayer();                // Mengambil pemain yang sedang giliran
    const Player& getCurrentPlayer() const;    // Versi hanya-baca

    Player& getPlayer(int index);              // Mengambil pemain (0 atau 1)
    const Player& getPlayer(int index) const;  // Versi hanya-baca
};

#endif
