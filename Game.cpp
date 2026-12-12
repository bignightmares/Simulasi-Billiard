#include "Game.h"
#include <sstream>
#include <cmath>

static const int WINDOW_W = 1280;
static const int WINDOW_H = 720;
static const int SUBSTEPS = 4;
static const float BALL_RADIUS = 16.f;
static const float POWER_DRAG_RANGE = 100.f;   // geser 100 piksel = power penuh
static const float GAME_OVER_DELAY = 1.5f;   // jeda (detik) agar bola terakhir sempat mengisi bulatan
static const float TABLE_FRAME = 44.f;         // tebal bingkai kayu meja (sama dengan di PoolTable)

static const char* stateName(GameState s) {
    switch (s) {
        case STATE_MENU:    return "MENU"; // Mengembalikan teks MENU
        case STATE_NAME_INPUT: return "INPUT NAMA"; // Mengembalikan teks INPUT NAMA
        case STATE_HOWTO:   return "HOW TO PLAY"; // Mengembalikan teks HOW TO PLAY
        case STATE_SETTING: return "SETTING"; // Mengembalikan teks SETTING
        case STATE_PLAYING: return "PLAYING"; // Mengembalikan teks PLAYING
        default:            return "GAME OVER"; // Mengembalikan teks GAME OVER
    }
}

Game::Game()
    : table(140.f, 150.f, 1000.f, 500.f), // Mengatur posisi dan ukuran meja biliar
      gameState(STATE_MENU), // Mengatur kondisi awal permainan ke menu
      charging(false), // Memastikan kekuatan pukulan belum dikumpulkan
      paused(false), // Permainan belum dijeda
      fpsLimit(60), // Batas FPS awal
      settingReturn(STATE_MENU), // Setting dibuka dari menu secara bawaan
      musicOn(true), // Musik menyala secara bawaan
      sfxOn(true), // Efek suara menyala secara bawaan
      volume(70), // Volume awal 70 persen
      dt(0.f) {} // Mengatur nilai awal delta time menjadi 0

void Game::initialize() {
    sf::ContextSettings settings;
    settings.antialiasingLevel = 4; // Tepi bentuk bulat dan huruf lebih halus
    window.create(sf::VideoMode(WINDOW_W, WINDOW_H), "SimulasiBilliard", sf::Style::Default, settings);
    // Memuat musik latar permainan dari folder assets
    if (backgroundMusic.openFromFile("assets/music.ogg")) {
        backgroundMusic.setLoop(true);
        backgroundMusic.setVolume((float)volume);

        if (musicOn) {
            backgroundMusic.play();
        }
    }
    // Memuat suara pukulan stik dari folder assets
    if (hitBuffer.loadFromFile("assets/cue_hit.ogg")) {
        hitSound.setBuffer(hitBuffer);
    }
    

    // Memuat suara foul dari folder assets
    if (foulBuffer.loadFromFile("assets/foul.ogg")) {
        foulSound.setBuffer(foulBuffer);
    }
    
    // Memuat suara hasil akhir dari folder assets
	if (winBuffer.loadFromFile("assets/happy.ogg")) {
	    winSound.setBuffer(winBuffer);
	}
    
	// Memuat suara bola objek masuk lubang dari folder assets
	if (pocketBuffer.loadFromFile("assets/victory.ogg")) {
	    pocketSound.setBuffer(pocketBuffer);
	}
    
    applyFps();
    setupBalls();

    ui.setupBackground((float)WINDOW_W, (float)WINDOW_H); // Membuat latar krem bermotif jejak kaki
    ui.setupMainMenu((float)WINDOW_W, (float)WINDOW_H); // Mengatur posisi tombol menu utama
    ui.setupNameInput((float)WINDOW_W, (float)WINDOW_H); // Mengatur posisi kolom dan tombol input nama
    ui.setupResultScreen((float)WINDOW_W, (float)WINDOW_H); // Mengatur posisi tombol layar hasil
    ui.setupHowTo((float)WINDOW_W, (float)WINDOW_H); // Mengatur posisi tombol halaman How To Play
    ui.setupSetting((float)WINDOW_W, (float)WINDOW_H); // Mengatur posisi tombol halaman Setting
    ui.setSoundSettings(musicOn, sfxOn, volume); // Menampilkan pengaturan suara saat ini

    ui.setupGameHud(); // Tombol menu 3 garis di pojok kiri atas (berisi Setting, Pause, Restart)
	setState(STATE_MENU);        // Permainan dimulai dari menu utama
    clock.restart();
}

void Game::setupBalls() {
    balls.clear();
    sf::FloatRect area = table.getPlayArea();
    float cy = area.top + area.height / 2.f;

    // 1 bola putih di sisi kiri
    balls.push_back(Ball(area.left + area.width * 0.25f, cy,
                         BALL_RADIUS, CUE_BALL, sf::Color::White));

    // 6 bola objek membentuk segitiga (1 + 2 + 3) di sisi kanan
    sf::Color colors[6] = {
        sf::Color(255, 215, 0), sf::Color(30, 100, 220), sf::Color(210, 40, 40),
        sf::Color(130, 50, 160), sf::Color(255, 130, 0), sf::Color(30, 150, 70)
    };
    float apexX = area.left + area.width * 0.70f;
    float dx = BALL_RADIUS * 2.f * 0.866f + 0.5f;
    float dy = BALL_RADIUS * 2.f + 0.5f;
    int idx = 0;
    for (int row = 0; row < 3; row++)
        for (int k = 0; k <= row; k++)
            balls.push_back(Ball(apexX + row * dx, cy + (k - row / 2.0f) * dy,
                                 BALL_RADIUS, OBJECT_BALL, colors[idx++]));
}

bool Game::anyBallMoving() const {
    for (size_t i = 0; i < balls.size(); i++)
        if (balls[i].isMoving()) return true;
    return false;
}

// Menjalankan simulasi singkat pada salinan bola untuk menebak apakah bola putih akan masuk lubang.
// Dipanggil tepat setelah pukulan dilepas, supaya suara pukulan tidak ikut terdengar saat foul.
bool Game::willCueBallScratch() {
    std::vector<Ball> sim = balls;                  // Salinan bola: permainan asli tidak terpengaruh
    const float STEP = 1.f / 60.f;                  // Waktu simulasi per frame
    const int MAX_FRAMES = 60 * 30;                 // Batas simulasi 30 detik

    for (int f = 0; f < MAX_FRAMES; f++) {
        for (int s = 0; s < SUBSTEPS; s++) {
            float d = STEP / SUBSTEPS;
            for (size_t i = 0; i < sim.size(); i++)
                sim[i].move(d);
            for (size_t i = 0; i < sim.size(); i++)
                table.checkPocket(sim[i]);
            if (sim[0].getIsPocketed()) return true; // Bola putih masuk lubang: foul
            for (size_t i = 0; i < sim.size(); i++)
                for (size_t j = i + 1; j < sim.size(); j++)
                    sim[i].checkCollision(sim[j]);
            for (size_t i = 0; i < sim.size(); i++)
                table.checkBoundary(sim[i]);
        }

        bool moving = false;
        for (size_t i = 0; i < sim.size(); i++)
            if (sim[i].isMoving()) { moving = true; break; }
        if (!moving) break;                          // Semua bola berhenti tanpa foul
    }
    return false;
}

// Mengecek apakah sebuah titik berada di atas meja (kain hijau dan bingkai kayunya)
bool Game::isOnTable(sf::Vector2f point) const {
    sf::FloatRect area = table.getPlayArea(); // Area kain hijau
    sf::FloatRect whole(area.left - TABLE_FRAME, area.top - TABLE_FRAME,
                        area.width + 2.f * TABLE_FRAME, area.height + 2.f * TABLE_FRAME); // Ditambah bingkai
    return whole.contains(point);
}

int Game::countObjectBallsLeft() const {
    int count = 0; // Menyimpan jumlah bola target yang masih di meja
    for (size_t i = 0; i < balls.size(); i++)
        if (balls[i].getType() == OBJECT_BALL && !balls[i].getIsPocketed())
            count++; // Menghitung bola target yang belum masuk lubang
    return count;
}

void Game::collectPocketedBalls(int shooter, bool award) {
    if (pocketedCounted.size() != balls.size())
        pocketedCounted.assign(balls.size(), 0);

    for (size_t i = 0; i < balls.size(); i++) {
        if (balls[i].getType() != OBJECT_BALL || !balls[i].getIsPocketed() || pocketedCounted[i])
            continue;
        pocketedCounted[i] = 1;
        if (award && shooter >= 0 && shooter <= 1)
            pocketedColors[shooter].push_back(balls[i].getColor());
    }
}

void Game::drawTurnInfo() {
    std::string message;                  // Pesan hasil pukulan terakhir
    sf::Color color = sf::Color(101, 67, 43);   // Warna pesan (cokelat)

    switch (session.getLastShotResult()) {
        case SHOT_POCKETED: {
            std::ostringstream oss; // Membuat teks pesan yang memuat jumlah poin
            oss << "Bola masuk! +" << session.getLastShotPocketed() << " poin, main lagi"; // 1 bola = 1 poin
            message = oss.str();
            color = sf::Color(46, 125, 60);
            break;
        }
        case SHOT_MISSED:
            message = "Tidak ada bola masuk, giliran berganti";
            break;
        case SHOT_FOUL:
            message = "Foul! Bola putih masuk, giliran berganti";
            color = sf::Color(192, 57, 43);
            break;
        default:
            break; // Belum ada hasil pukulan: tidak ada pesan
    }

    ui.drawTurnInfo(window, session.getCurrentPlayer().getName(), message, color);
}

void Game::drawScoreboard() {
    ui.drawScoreboard(window,
                      session.getPlayer(0).getName(), session.getPlayer(0).getScore(),
                      session.getPlayer(1).getName(), session.getPlayer(1).getScore(),
                      session.getCurrentPlayerIndex(),
                      pocketedColors[0], pocketedColors[1]);
}

void Game::drawResultScreen() {
    std::string headline; // Tulisan besar di layar hasil

    switch (session.getResult()) {
        case RESULT_PLAYER1_WIN:
            headline = session.getPlayer(0).getName() + " Menang!";
            break;
        case RESULT_PLAYER2_WIN:
            headline = session.getPlayer(1).getName() + " Menang!";
            break;
        case RESULT_DRAW:
            headline = "Seri!";
            break;
        default:
            headline = "Permainan Selesai"; // Hasil belum ditentukan (misalnya lewat tombol uji 3)
            break;
    }

    ui.drawResultScreen(window, headline,
                        session.getPlayer(0).getName(), session.getPlayer(0).getScore(), session.getPlayer(0).getShotCount(),
                        session.getPlayer(1).getName(), session.getPlayer(1).getScore(), session.getPlayer(1).getShotCount(),
                        session.getWinnerIndex());
}

void Game::setState(GameState newState) {
    bool enteringGameOver = (newState == STATE_GAME_OVER && gameState != STATE_GAME_OVER);
    bool leavingGameOver  = (gameState == STATE_GAME_OVER && newState != STATE_GAME_OVER);

    gameState = newState; // Mengubah kondisi permainan
    gameOverPending = false;   
    charging = false; // Menghentikan proses pengumpulan kekuatan
    cue.resetPower(); // Mengatur ulang kekuatan pukulan

    if (enteringGameOver) {
        backgroundMusic.pause();              // Musik latar dijeda selama layar hasil
        if (sfxOn) {
            winSound.setLoop(true);           // Suara hasil terus berulang
            winSound.setVolume((float)volume);
            winSound.play();
        }
    }

    if (leavingGameOver) {
        winSound.stop();                      // Suara hasil berhenti saat keluar dari layar hasil
        if (musicOn) backgroundMusic.play();  // Musik latar lanjut dari titik terakhir
    }
}
void Game::startNewGame() {
    setupBalls();            // Mengatur ulang posisi bola
    pocketedColors[0].clear();
	pocketedColors[1].clear();
	pocketedCounted.assign(balls.size(), 0);
    cue.setAiming(true);     // Mengaktifkan kembali mode membidik
    paused = false;          // Permainan baru tidak dalam keadaan jeda
    ui.setPaused(false);     // Tombol kembali bertuliskan PAUSE
    ui.closeGameMenu();      // Menu 3 garis ditutup saat permainan baru dimulai

    // Memulai pertandingan baru dengan nama dari halaman input nama
    session.startMatch(ui.getPlayerName(0), ui.getPlayerName(1), countObjectBallsLeft());

    setState(STATE_PLAYING); // Mengatur state menjadi bermain
}

// Membuka halaman input nama pemain (dipanggil dari menu utama)
void Game::openNameInput() {
    ui.beginNameInput();            // Menyiapkan halaman input nama
    setState(STATE_NAME_INPUT);     // Mengubah state menjadi input nama
}

// Membuka halaman Setting; Back akan kembali ke halaman asal
void Game::openSetting(GameState from) {
    settingReturn = from;                // Mengingat halaman asal
    if (from == STATE_PLAYING) {
        paused = true;                   // Permainan dijeda selama Setting dibuka
        ui.setPaused(true);
    }
    setState(STATE_SETTING);             // Mengubah state menjadi Setting
}

// Menjeda atau melanjutkan permainan
void Game::togglePause() {
    paused = !paused;
    ui.setPaused(paused);                // Mengganti tulisan tombol PAUSE / RESUME
    if (paused) {
        charging = false;                // Menghentikan pengumpulan kekuatan
        cue.resetPower();
    }
}

// Menerapkan batas FPS
void Game::applyFps() {
    window.setFramerateLimit(fpsLimit);
}

void Game::handleEvents() {
    sf::Event event; // Menyimpan informasi event yang terjadi

    while (window.pollEvent(event)) { // Mengecek setiap event dari pemain
        if (event.type == sf::Event::Closed)
            window.close(); // Menutup jendela permainan

        // Tombol pintas hanya aktif di luar halaman input nama (supaya tidak bentrok saat mengetik)
        if (event.type == sf::Event::KeyPressed && gameState != STATE_NAME_INPUT) {
            // Mengganti GameState menggunakan tombol angka (untuk menguji)
            if (event.key.code == sf::Keyboard::Num1) setState(STATE_MENU);
            if (event.key.code == sf::Keyboard::Num2) setState(STATE_PLAYING);
            if (event.key.code == sf::Keyboard::Num3) setState(STATE_GAME_OVER);
            if (event.key.code == sf::Keyboard::Num4) session.getPlayer(0).addScore(1); // Uji: tambah skor pemain 1
            if (event.key.code == sf::Keyboard::Num5) session.getPlayer(1).addScore(1); // Uji: tambah skor pemain 2
            if (event.key.code == sf::Keyboard::Num6) session.shotEnded(0); // Uji: anggap semua bola target habis

            // R: mengulang permainan (hanya saat bermain atau game over)
            if (event.key.code == sf::Keyboard::R &&
                (gameState == STATE_PLAYING || gameState == STATE_GAME_OVER))
                startNewGame();
        }

        if (gameState == STATE_PLAYING) {
            // Esc: kembali ke menu utama
            if (event.type == sf::Event::KeyPressed &&
                event.key.code == sf::Keyboard::Escape)
                setState(STATE_MENU);

            // P: jeda atau lanjutkan permainan
            if (event.type == sf::Event::KeyPressed &&
                event.key.code == sf::Keyboard::P)
                togglePause();

            if (event.type == sf::Event::MouseButtonPressed &&
                event.mouseButton.button == sf::Mouse::Left) {
                sf::Vector2f mouse = window.mapPixelToCoords(
                    sf::Vector2i(event.mouseButton.x, event.mouseButton.y)); // Posisi klik mouse
                int clicked = ui.getClickedGameButton(mouse);

				if (clicked == GAME_BTN_MENU) ui.toggleGameMenu();
				else if (clicked == GAME_BTN_SETTING) { ui.closeGameMenu(); openSetting(STATE_PLAYING); }
				else if (clicked == GAME_BTN_PAUSE) { ui.closeGameMenu(); togglePause(); }
				else if (clicked == GAME_BTN_RESTART) { ui.closeGameMenu(); startNewGame(); }
				else if (clicked == GAME_BTN_BACK) {                 // Klik MAIN MENU: kembali ke menu utama
					ui.closeGameMenu();
					paused = false;
					ui.setPaused(false);
					setState(STATE_MENU);
				}
				else if (ui.isGameMenuOpen()) ui.closeGameMenu();   // klik di luar menu: hanya menutup menu
				else if (!paused && cue.getIsAiming() && isOnTable(mouse)) {
                    charging = true;        // Mulai mengatur kekuatan
                    dragStart = mouse;      // Titik awal geseran mouse
                    cue.resetPower();
                }
            }

            if (event.type == sf::Event::MouseButtonReleased &&
                event.mouseButton.button == sf::Mouse::Left && charging) {
                float shotRatio = cue.getPowerRatio(); // Membaca kekuatan sebelum di-reset
                cue.releaseShot(balls[0]); // Melakukan pukulan pada bola putih
                if (shotRatio > 0.f && sfxOn && !willCueBallScratch()) { // Jika akan foul, hanya suara foul yang diputar
                    hitSound.setVolume(volume * (0.4f + 0.6f * shotRatio)); // Makin kuat pukulan, makin keras suaranya
                    hitSound.play(); // Memutar suara pukulan
                }
                cue.resetPower(); // Mengatur ulang kekuatan pukulan
                charging = false; // Mengakhiri proses pengumpulan kekuatan
            }
        } else if (gameState == STATE_MENU) {
            // Memproses input menu utama
            if (event.type == sf::Event::KeyPressed) {
                if (event.key.code == sf::Keyboard::Return) openNameInput(); // Enter: ke input nama
                if (event.key.code == sf::Keyboard::Escape) window.close();  // Esc: keluar
            }

            if (event.type == sf::Event::MouseButtonPressed &&
                event.mouseButton.button == sf::Mouse::Left) {
                sf::Vector2f mouse = window.mapPixelToCoords(
                    sf::Vector2i(event.mouseButton.x, event.mouseButton.y)); // Posisi klik mouse
                int clicked = ui.getClickedMenuButton(mouse); // Mengecek tombol yang diklik

                if (clicked == MENU_START) openNameInput();               // Klik Play
                else if (clicked == MENU_HOWTO) setState(STATE_HOWTO);    // Klik How To Play
                else if (clicked == MENU_SETTING) openSetting(STATE_MENU); // Klik Setting
                else if (clicked == MENU_EXIT) window.close();            // Klik Exit
            }
        } else if (gameState == STATE_NAME_INPUT) {
            // Mengetik nama pemain
            if (event.type == sf::Event::TextEntered)
                ui.typeCharacter(event.text.unicode); // Menambah atau menghapus karakter nama

            if (event.type == sf::Event::KeyPressed) {
                if (event.key.code == sf::Keyboard::Tab)
                    ui.switchField(); // Pindah ke kolom nama lainnya

                if (event.key.code == sf::Keyboard::Escape)
                    setState(STATE_MENU); // Kembali ke menu utama

                if (event.key.code == sf::Keyboard::Return) {
                    if (ui.getActiveField() == 0)
                        ui.setActiveField(1);          // Dari nama pemain 1 pindah ke pemain 2
                    else if (ui.validateNames())
                        startNewGame();                // Dari nama pemain 2: mulai jika nama valid
                }
            }

            if (event.type == sf::Event::MouseButtonPressed &&
                event.mouseButton.button == sf::Mouse::Left) {
                sf::Vector2f mouse = window.mapPixelToCoords(
                    sf::Vector2i(event.mouseButton.x, event.mouseButton.y)); // Posisi klik mouse
                int clicked = ui.handleNameClick(mouse); // Memproses klik pada kolom atau tombol

                if (clicked == NAME_BTN_START && ui.validateNames()) startNewGame(); // Klik Mulai
                else if (clicked == NAME_BTN_BACK) setState(STATE_MENU);             // Klik Kembali
            }
        } else if (gameState == STATE_HOWTO) {
            // Memproses input halaman How To Play
            if (event.type == sf::Event::KeyPressed &&
                (event.key.code == sf::Keyboard::Escape || event.key.code == sf::Keyboard::BackSpace))
                setState(STATE_MENU); // Esc: kembali ke menu utama

            if (event.type == sf::Event::MouseButtonPressed &&
                event.mouseButton.button == sf::Mouse::Left) {
                sf::Vector2f mouse = window.mapPixelToCoords(
                    sf::Vector2i(event.mouseButton.x, event.mouseButton.y)); // Posisi klik mouse
                if (ui.getClickedHowToButton(mouse) == HOWTO_BTN_BACK)
                    setState(STATE_MENU); // Klik Back
            }
        } else if (gameState == STATE_SETTING) {
            // Memproses input halaman Setting
            if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Escape)
                setState(settingReturn); // Esc: kembali ke halaman asal

            if (event.type == sf::Event::MouseButtonPressed &&
                event.mouseButton.button == sf::Mouse::Left) {
                sf::Vector2f mouse = window.mapPixelToCoords(
                    sf::Vector2i(event.mouseButton.x, event.mouseButton.y)); // Posisi klik mouse
                int clicked = ui.getClickedSettingButton(mouse);

               if (clicked == SETTING_BTN_MUSIC) {
			   musicOn = !musicOn;
			   if (musicOn) {
			   backgroundMusic.play();
			   } else {
			   backgroundMusic.pause();
			   }
			   } else if (clicked == SETTING_BTN_SFX) {
                    sfxOn = !sfxOn;           // Efek suara ON / OFF (hanya disimpan, belum ada suara)
                } else if (clicked == SETTING_BTN_VOL_DOWN) {
                    volume -= 10;             // Volume turun 10
                    if (volume < 0) volume = 0;
                } else if (clicked == SETTING_BTN_VOL_UP) {
                    volume += 10;             // Volume naik 10
                    if (volume > 100) volume = 100;
                } else if (clicked == SETTING_BTN_BACK) {
                    setState(settingReturn);  // Klik Back
                }

                ui.setSoundSettings(musicOn, sfxOn, volume); // Menyegarkan tampilan pengaturan suara
                backgroundMusic.setVolume((float)volume);
            }
        } else if (gameState == STATE_GAME_OVER) {
            // Memproses input layar hasil
            if (event.type == sf::Event::KeyPressed) {
                if (event.key.code == sf::Keyboard::Return) startNewGame();       // Enter: main lagi
                if (event.key.code == sf::Keyboard::Escape) setState(STATE_MENU); // Esc: menu utama
            }

            if (event.type == sf::Event::MouseButtonPressed &&
                event.mouseButton.button == sf::Mouse::Left) {
                sf::Vector2f mouse = window.mapPixelToCoords(
                    sf::Vector2i(event.mouseButton.x, event.mouseButton.y)); // Posisi klik mouse
                int clicked = ui.getClickedResultButton(mouse); // Mengecek tombol yang diklik

                if (clicked == RESULT_BTN_AGAIN) startNewGame();         // Klik Play Again
                else if (clicked == RESULT_BTN_MENU) setState(STATE_MENU); // Klik Main Menu
            }
        }
    }
}

void Game::update() {
    dt = clock.restart().asSeconds(); // Menghitung waktu antarframe
    if (dt > 0.033f) dt = 0.033f; // Membatasi waktu antarframe

	if (gameState == STATE_MENU)
    	ui.updateMenuHover(window.mapPixelToCoords(sf::Mouse::getPosition(window))); // Menyorot tombol di bawah mouse

	if (gameState == STATE_NAME_INPUT)
        ui.updateNameHover(window.mapPixelToCoords(sf::Mouse::getPosition(window))); // Menyorot tombol di halaman input nama

    if (gameState == STATE_GAME_OVER)
        ui.updateResultHover(window.mapPixelToCoords(sf::Mouse::getPosition(window))); // Menyorot tombol di layar hasil

    if (gameState == STATE_HOWTO)
        ui.updateHowToHover(window.mapPixelToCoords(sf::Mouse::getPosition(window))); // Menyorot tombol di How To Play

    if (gameState == STATE_SETTING)
        ui.updateSettingHover(window.mapPixelToCoords(sf::Mouse::getPosition(window))); // Menyorot tombol di Setting

    if (gameState == STATE_PLAYING)
        ui.updateGameHover(window.mapPixelToCoords(sf::Mouse::getPosition(window))); // Menyorot tombol Setting, Pause, Restart

    if (gameState != STATE_PLAYING || paused) return; // Menghentikan proses fisika jika tidak bermain atau dijeda

    sf::Vector2f mouse = window.mapPixelToCoords(sf::Mouse::getPosition(window)); // Mengambil posisi mouse

    if (cue.getIsAiming()) {
    if (charging) {
        // Arah bidikan dikunci (dari bola putih ke sasaran)
        sf::Vector2f dir(std::cos(cue.getAngle()), std::sin(cue.getAngle()));
        sf::Vector2f d = mouse - dragStart;                 // seberapa jauh mouse digeser sejak klik
        float pull = -(d.x * dir.x + d.y * dir.y);          // gerak berlawanan arah bidikan = tarik stik ke belakang
        cue.setPowerRatio(pull / POWER_DRAG_RANGE);         // makin jauh ditarik, makin besar power
    } else if (isOnTable(mouse)) {
        cue.aim(mouse, balls[0].getPosition());             // stik hanya mengarah saat kursor berada di atas meja
    }
	}

    // Memperbarui pergerakan dan tabrakan bola
    for (int s = 0; s < SUBSTEPS; s++) {
        float d = dt / SUBSTEPS; // Membagi waktu menjadi beberapa langkah kecil

        for (size_t i = 0; i < balls.size(); i++)
            balls[i].move(d); // Menggerakkan setiap bola
            
        for (size_t i = 0; i < balls.size(); i++) {
		    // Mengecek apakah bola masuk lubang; indeks 0 adalah bola putih
		    if (table.checkPocket(balls[i]) && sfxOn) {
		        if (i == 0) {
		            hitSound.stop();                    // Pastikan suara pukulan tidak ikut terdengar
		            foulSound.setVolume((float)volume); // Bola putih masuk lubang: foul
		            foulSound.play();
		        } else {
		            pocketSound.setVolume((float)volume); // Bola objek masuk lubang
		            pocketSound.play();
		        }
		    }
		}

        for (size_t i = 0; i < balls.size(); i++)
            for (size_t j = i + 1; j < balls.size(); j++)
                balls[i].checkCollision(balls[j]); // Mengecek tabrakan antarbola

        for (size_t i = 0; i < balls.size(); i++)
            table.checkBoundary(balls[i]); // Mengecek pantulan bola pada dinding meja
    }
	
	// Mengembalikan bola putih ke posisi awal jika masuk lubang
    if (balls[0].getIsPocketed() && !anyBallMoving()) {
        session.cueBallPocketed();  // Melaporkan foul: bola putih masuk lubang
        balls[0].resetPosition();   // Bola putih kembali ke posisi awal dan aktif lagi
    }
    
	    // Mengatur jalannya pertandingan: mencatat awal dan akhir setiap pukulan
    bool ballsMoving = anyBallMoving(); // Mengecek apakah masih ada bola yang bergerak
    if (!session.isShotInProgress() && ballsMoving)
        session.shotStarted();                          // Bola mulai bergerak: pukulan dimulai
    else if (session.isShotInProgress() && !ballsMoving) {
	    int shooter = session.getCurrentPlayerIndex();   // catat penembak sebelum giliran berganti
	    session.shotEnded(countObjectBallsLeft());
	    collectPocketedBalls(shooter, session.getLastShotResult() == SHOT_POCKETED);
	}

    if (session.isFinished() && gameState == STATE_PLAYING) {
	    if (!gameOverPending) {
	        gameOverPending = true;       // Mulai jeda: bulatan bola terakhir sempat terisi dan terlihat
	        gameOverClock.restart();
	    }
	    cue.setAiming(false);             // Sembunyikan stik dan cegah pukulan baru selama jeda
	    if (gameOverClock.getElapsedTime().asSeconds() >= GAME_OVER_DELAY)
	        setState(STATE_GAME_OVER);    // Setelah jeda, baru pindah ke layar hasil
	    return;                           // Lewati kode yang mengaktifkan stik kembali
	}
	    
    // Menampilkan stik kembali setelah semua bola berhenti
    if (!cue.getIsAiming() && !anyBallMoving())
        cue.setAiming(true); // Mengaktifkan kembali mode membidik
}

void Game::render() {
    window.clear(sf::Color(249, 237, 228)); // Membersihkan tampilan sebelumnya

    if (gameState == STATE_MENU) {
        ui.drawMainMenu(window); // Menggambar menu utama
    } else if (gameState == STATE_NAME_INPUT) {
        ui.drawNameInput(window); // Menggambar halaman input nama pemain
    } else if (gameState == STATE_HOWTO) {
        ui.drawHowTo(window); // Menggambar halaman How To Play
    } else if (gameState == STATE_SETTING) {
        ui.drawSetting(window); // Menggambar halaman Setting
    } else if (gameState == STATE_GAME_OVER) {
        drawResultScreen(); // Menampilkan pemenang atau seri
    } else {
        ui.drawBackground(window); // Latar krem di belakang meja

        table.draw(window); // Menggambar meja biliar

        for (size_t i = 0; i < balls.size(); i++)
            balls[i].draw(window); // Menggambar seluruh bola

        cue.draw(window, balls); // Menggambar stik dan garis penunjuk arah

        drawScoreboard();
		ui.drawPowerBar(window, cue.getPowerRatio());
		drawTurnInfo();
		ui.drawGameHud(window);

        if (paused) {
            sf::FloatRect area = table.getPlayArea();
            ui.drawPausePanel(window, area.left + area.width / 2.f, area.top + area.height / 2.f); // Panel jeda
        }
    }

    std::ostringstream judul; // Membuat teks untuk judul jendela
    judul << "SimulasiBilliard  |  State: " << stateName(gameState)
          << "  |  Kekuatan: " << (int)(cue.getPowerRatio() * 100) << "%"; // Menampilkan state dan persentase kekuatan

    if (gameState == STATE_PLAYING)
        judul << "  |  " << session.getPlayer(0).getName() << " (" << session.getPlayer(0).getScore() << ") vs "
              << session.getPlayer(1).getName() << " (" << session.getPlayer(1).getScore() << ")"
              << "  |  Bola tersisa: " << session.getBallsRemaining(); // Menampilkan nama, skor, dan sisa bola

    window.setTitle(judul.str()); // Memperbarui judul jendela
    window.display(); // Menampilkan seluruh hasil gambar ke layar
}

void Game::run() {
    initialize(); // Menyiapkan seluruh komponen permainan

    while (window.isOpen()) { // Mengulang selama jendela masih terbuka
        handleEvents(); // Memproses input pemain
        update();       // Memperbarui kondisi dan pergerakan permainan
        render();       // Menampilkan hasil permainan ke layar
    }
}

int main() {
    Game game;
    game.run();
    return 0;
}
