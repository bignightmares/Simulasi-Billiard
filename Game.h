#ifndef GAME_H
#define GAME_H

#include <vector>
#include "Types.h"
#include "Ball.h"
#include <SFML/Audio.hpp>
#include "Cue.h"
#include "PoolTable.h"
#include "GameUI.h"
#include "GameSession.h"

class Game {
private:
    sf::RenderWindow window;    // Membuat jendela permainan
    sf::Music backgroundMusic;
    sf::SoundBuffer hitBuffer;  // Menyimpan data suara pukulan stik
    sf::Sound hitSound;         // Memutar suara pukulan stik
    sf::SoundBuffer foulBuffer; // Menyimpan data suara foul
    sf::Sound foulSound;        // Memutar suara foul
	sf::SoundBuffer pocketBuffer; // Menyimpan data suara bola masuk lubang
	sf::Sound pocketSound;        // Memutar suara bola objek masuk lubang
	sf::SoundBuffer winBuffer; // Menyimpan data suara hasil akhir
	sf::Sound winSound;        // Memutar suara saat hasil akhir tampil
    PoolTable table;            // Menyimpan objek meja biliar
    Cue cue;                    // Menyimpan objek stik biliar
    GameUI ui;                  // Menyimpan tampilan menu dan teks
    GameSession session;        // Menyimpan data pemain dan jalannya pertandingan
    std::vector<Ball> balls;    // Menyimpan semua bola dalam permainan
	std::vector<sf::Color> pocketedColors[2]; // Warna bola yang dimasukkan tiap pemain
	std::vector<char> pocketedCounted;        // Penanda bola yang sudah dicatat
    GameState gameState;        // Menyimpan kondisi permainan

    bool charging;              // Menandai saat tombol mouse ditahan
    bool gameOverPending;       // true saat pertandingan sudah selesai dan menunggu jeda sebelum layar hasil
	sf::Clock gameOverClock;    // Menghitung lama jeda sebelum layar hasil
    sf::Vector2f dragStart;     // Posisi mouse saat klik mulai ditahan
    bool paused;                // Menandai permainan sedang dijeda
    int fpsLimit;               // Batas frame per detik (30 atau 60)
    GameState settingReturn;    // Halaman tujuan saat tombol Back di Setting ditekan
    bool musicOn;               // Mengatur musik latar ON / OFF
    bool sfxOn;                 // Pengaturan efek suara ON / OFF
    int volume;                 // Volume musik 0 sampai 100
    float dt;                   // Menyimpan waktu antarframe
    sf::Clock clock;            // Menghitung waktu permainan

    void setupBalls();          // Mengatur posisi awal bola
    bool anyBallMoving() const; // Mengecek apakah masih ada bola bergerak
    bool willCueBallScratch();  // Memprediksi apakah pukulan yang baru dilepas membuat bola putih masuk lubang (foul)
    bool isOnTable(sf::Vector2f point) const; // Mengecek apakah titik berada di atas meja (termasuk bingkai)
    int countObjectBallsLeft() const; // Menghitung bola target yang masih ada di meja
    void collectPocketedBalls(int shooter, bool award);
    void drawTurnInfo();              // Menampilkan giliran pemain dan hasil pukulan terakhir
    void drawScoreboard();            // Menampilkan nama dan skor kedua pemain
    void drawResultScreen();          // Menampilkan layar hasil (pemenang atau seri)
	void setState(GameState newState); // Mengubah kondisi permainan
    void startNewGame();        // Memulai permainan baru dari awal
    void openNameInput();       // Membuka halaman input nama pemain
    void openSetting(GameState from); // Membuka halaman Setting dari menu atau dari permainan
    void togglePause();         // Menjeda atau melanjutkan permainan
    void applyFps();            // Menerapkan batas FPS ke jendela

public:
    Game();          // Membuat objek Game
    void initialize();    // Menginisialisasi permainan
    void handleEvents();  // Mengatur input pemain
    void update();        // Memperbarui kondisi permainan
    void render();        // Menggambar tampilan permainan
    void run();           // Menjalankan seluruh proses permainan
};

#endif
