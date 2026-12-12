#ifndef GAMEUI_H
#define GAMEUI_H

#include <vector>
#include <string>
#include "Types.h"

// Nomor tombol pada menu utama
enum MenuButtonId { MENU_START, MENU_HOWTO, MENU_SETTING, MENU_EXIT, MENU_BUTTON_COUNT };

// Nomor tombol pada halaman input nama
enum NameButtonId { NAME_BTN_START, NAME_BTN_BACK, NAME_BTN_COUNT };

// Nomor tombol pada layar hasil
enum ResultButtonId { RESULT_BTN_AGAIN, RESULT_BTN_MENU, RESULT_BTN_COUNT };

// Nomor tombol pada bagian atas layar permainan (di kanan papan skor)
enum GameButtonId { GAME_BTN_SETTING, GAME_BTN_PAUSE, GAME_BTN_RESTART, GAME_BTN_BACK, GAME_BTN_COUNT, GAME_BTN_MENU = GAME_BTN_COUNT };

// Nomor tombol pada halaman How To Play
enum HowToButtonId { HOWTO_BTN_BACK, HOWTO_BTN_COUNT };

// Nomor tombol pada halaman Setting
enum SettingButtonId { SETTING_BTN_MUSIC, SETTING_BTN_SFX, SETTING_BTN_VOL_DOWN, SETTING_BTN_VOL_UP, SETTING_BTN_BACK, SETTING_BTN_COUNT };

class GameUI {
private:
    sf::Font font;                    // Font biasa untuk teks
    sf::Font fontBold;                // Font tebal untuk judul dan tombol
    bool fontLoaded;                  // Menandai apakah font berhasil dimuat
    bool boldLoaded;                  // Menandai apakah font tebal berhasil dimuat

    float screenW;                    // Lebar layar (dipakai untuk menengahkan tampilan)
    float screenH;                    // Tinggi layar

    // ----- Gambar dari folder assets -----
    sf::Texture bgImage;              // assets/background.png  (latar bermotif jejak kaki)
    sf::Texture catImage;             // assets/cat.png         (kucing di samping judul)
    sf::Texture pawImage;             // assets/paw.png         (ikon jejak kaki)
    sf::Texture decoImage;            // assets/deco_menu.png   (stik dan bola di menu utama)
    bool bgImageLoaded;               // true jika background.png berhasil dimuat
    std::string missingImages;        // Daftar gambar yang gagal dimuat (kosong jika semua berhasil)
    void loadImages();                // Memuat semua gambar di atas

    std::vector<Button> menuButtons;    // Tombol menu utama
    std::vector<Button> nameButtons;    // Tombol Start dan Back
    std::vector<Button> resultButtons;  // Tombol layar hasil
    std::vector<Button> gameButtons;    // Tombol Setting, Pause, Restart (di dalam menu 3 garis)
	Button menuButton;                  // Tombol menu 3 garis di pojok kiri atas
	bool gameMenuOpen;                  // true jika menu sedang terbuka
	sf::FloatRect menuPanel;            // Area kotak menu di bawah tombol 3 garis
    std::vector<Button> howToButtons;   // Tombol Back pada How To Play
    std::vector<Button> settingButtons; // Tombol musik, efek suara, volume, dan Back pada Setting
    int volumeValue;                    // Volume yang ditampilkan di halaman Setting (0 sampai 100)

    // ----- Halaman input nama -----
    std::string playerNames[2];       // Menyimpan nama pemain 1 dan pemain 2
    int activeField;                  // Kolom yang sedang diisi (0 atau 1)
    std::string errorMessage;         // Pesan kesalahan yang ditampilkan
    sf::FloatRect fieldBounds[2];     // Area kolom nama pemain
    sf::Clock cursorClock;            // Mengatur kedipan kursor

    // ----- Bantuan menggambar teks -----
    sf::Text makeText(const std::string& str, unsigned size, sf::Color color, bool bold,
                      float maxWidth) const;   // Membuat teks (otomatis mengecil jika melebihi maxWidth)
    void drawCenteredText(sf::RenderTarget& target, const std::string& str,
                          float centerX, float centerY, unsigned size, sf::Color color,
                          bool bold = true, float maxWidth = 0.f);
    void drawLeftText(sf::RenderTarget& target, const std::string& str,
                      float x, float centerY, unsigned size, sf::Color color,
                      bool bold = true, float maxWidth = 0.f);
    void drawRightText(sf::RenderTarget& target, const std::string& str,
                       float rightX, float centerY, unsigned size, sf::Color color,
                       bool bold = true, float maxWidth = 0.f);

    // ----- Bantuan menggambar bentuk -----
    void drawButton(sf::RenderTarget& target, const Button& b, bool paw = true,
                    unsigned textSize = 24, float radius = 12.f);  // Tombol krem bersudut membulat
    void drawTitle(sf::RenderTarget& target, const std::string& text,
                   float centerY, unsigned size);                  // Judul halaman + kucing
    void drawMenuDecoration(sf::RenderTarget& target);             // Stik dan bola di kiri bawah menu

    // ----- Bantuan umum tombol -----
    static void setHover(std::vector<Button>& list, sf::Vector2f mouse);
    static int clickedIn(const std::vector<Button>& list, sf::Vector2f mouse);
    static Button makeButton(float x, float y, float w, float h, const std::string& label);

public:
    GameUI(); // Memuat font

    // ----- Latar -----
    void setupBackground(float windowW, float windowH); // Menyimpan ukuran layar untuk latar (panggil setelah window dibuat)
    void drawBackground(sf::RenderWindow& window);      // Menggambar latar

    // ----- Menu utama -----
    void setupMainMenu(float windowW, float windowH);   // Mengatur posisi tombol menu
    void updateMenuHover(sf::Vector2f mouse);           // Menyorot tombol di bawah mouse
    int getClickedMenuButton(sf::Vector2f mouse) const; // Nomor tombol yang diklik (-1 jika tidak ada)
    void drawMainMenu(sf::RenderWindow& window);        // Menggambar menu utama

    // ----- Halaman input nama -----
    void setupNameInput(float windowW, float windowH);  // Mengatur posisi kolom dan tombol
    void beginNameInput();                              // Memulai halaman input (kolom 1 aktif)
    void updateNameHover(sf::Vector2f mouse);           // Menyorot tombol di bawah mouse
    void typeCharacter(sf::Uint32 unicode);             // Menambah atau menghapus karakter nama
    void switchField();                                 // Pindah ke kolom lainnya
    void setActiveField(int index);                     // Memilih kolom tertentu
    int getActiveField() const;                         // Mengambil kolom yang aktif
    int handleNameClick(sf::Vector2f mouse);            // Memproses klik (nomor tombol, atau -1)
    bool validateNames();                               // Mengecek nama; true jika boleh mulai
    std::string getPlayerName(int index) const;         // Mengambil nama pemain
    void drawNameInput(sf::RenderWindow& window);       // Menggambar halaman input nama

    // ----- Layar permainan -----
    void setupGameHud();
	void toggleGameMenu();
	void closeGameMenu();
	bool isGameMenuOpen() const;
    void updateGameHover(sf::Vector2f mouse);           // Menyorot tombol di bawah mouse
    int getClickedGameButton(sf::Vector2f mouse) const; // Nomor tombol yang diklik (-1 jika tidak ada)
    void setPaused(bool paused);                        // Mengganti tulisan tombol Pause / Resume
    void drawGameHud(sf::RenderWindow& window);         // Menggambar tombol Setting, Pause, Restart
    void drawTurnInfo(sf::RenderWindow& window, const std::string& playerName,
                      const std::string& message, sf::Color messageColor); // Menampilkan hasil pukulan terakhir
    void drawScoreboard(sf::RenderWindow& window,
                    const std::string& name1, int score1,
                    const std::string& name2, int score2,
                    int activePlayer,
                    const std::vector<sf::Color>& pocketed1,
                    const std::vector<sf::Color>& pocketed2);
    void drawPowerBar(sf::RenderWindow& window, float ratio);         // Menampilkan indikator kekuatan (0 sampai 1)
    void drawPausePanel(sf::RenderWindow& window, float centerX, float centerY); // Menampilkan panel jeda

    // ----- Layar hasil -----
    void setupResultScreen(float windowW, float windowH);   // Mengatur posisi tombol layar hasil
    void updateResultHover(sf::Vector2f mouse);             // Menyorot tombol di bawah mouse
    int getClickedResultButton(sf::Vector2f mouse) const;   // Nomor tombol yang diklik (-1 jika tidak ada)
    void drawResultScreen(sf::RenderWindow& window, const std::string& headline,
                          const std::string& name1, int score1, int shots1,
                          const std::string& name2, int score2, int shots2,
                          int winnerIndex);                 // Menggambar layar hasil

    // ----- Halaman How To Play -----
    void setupHowTo(float windowW, float windowH);          // Mengatur posisi tombol
    void updateHowToHover(sf::Vector2f mouse);              // Menyorot tombol di bawah mouse
    int getClickedHowToButton(sf::Vector2f mouse) const;    // Nomor tombol yang diklik (-1 jika tidak ada)
    void drawHowTo(sf::RenderWindow& window);               // Menggambar cara bermain

    // ----- Halaman Setting -----
    void setupSetting(float windowW, float windowH);        // Mengatur posisi tombol
    void updateSettingHover(sf::Vector2f mouse);            // Menyorot tombol di bawah mouse
    int getClickedSettingButton(sf::Vector2f mouse) const;  // Nomor tombol yang diklik (-1 jika tidak ada)
    void setSoundSettings(bool musicOn, bool sfxOn, int volume); // Menampilkan pengaturan suara saat ini
    void drawSetting(sf::RenderWindow& window);             // Menggambar halaman setting
};

#endif
