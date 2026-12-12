#include "GameUI.h"
#include <sstream>
#include <cmath>
#include <cctype>

// Karakter titik tengah (bullet) dalam UTF-8 (ditulis dengan kode supaya aman di editor mana pun)
#define BULLET "\xE2\x80\xA2"

static const float PI = 3.14159265f;

static const size_t MAX_NAME_LENGTH = 12;     // Panjang maksimal nama

// ----- Palet warna (krem, cokelat, dan merah muda lembut sesuai wireframe) -----
static const sf::Color COL_BG(249, 237, 228);         // Latar krem
static const sf::Color COL_BROWN(101, 67, 43);        // Judul dan teks utama
static const sf::Color COL_BROWN_SOFT(125, 92, 72);   // Teks kecil
static const sf::Color COL_INK(92, 62, 44);           // Garis kucing
static const sf::Color COL_BTN(252, 231, 220);        // Isi tombol
static const sf::Color COL_BTN_HOVER(253, 213, 193);  // Isi tombol saat disorot
static const sf::Color COL_OUTLINE(55, 38, 28);       // Garis tepi tombol
static const sf::Color COL_OUTLINE_HOVER(25, 16, 10); // Garis tepi tombol saat disorot
static const sf::Color COL_PANEL(255, 252, 248);      // Isi kotak putih krem
static const sf::Color COL_GREEN(30, 100, 58);        // Teks tombol PLAY
static const sf::Color COL_RED(200, 50, 60);          // Teks tombol EXIT
static const sf::Color COL_ACCENT(190, 75, 55);       // Penanda pemain yang sedang giliran
static const sf::Color COL_HALO(255, 246, 240);       // Lingkaran terang di belakang jejak kaki

// Menghapus spasi di awal dan akhir teks
static std::string trimSpaces(const std::string& s) {
    size_t first = s.find_first_not_of(' ');
    if (first == std::string::npos) return "";
    size_t last = s.find_last_not_of(' ');
    return s.substr(first, last - first + 1);
}

// Mengubah huruf kecil menjadi huruf besar
static std::string toUpper(const std::string& s) {
    std::string r = s;
    for (size_t i = 0; i < r.size(); i++)
        r[i] = (char)std::toupper((unsigned char)r[i]);
    return r;
}

// Mengubah angka menjadi teks
static std::string numberText(int n) {
    std::ostringstream oss;
    oss << n;
    return oss.str();
}

// =====================================================
//  BENTUK DASAR
// =====================================================

// Membuat persegi panjang bersudut membulat (titik acuan di pojok kiri atas)
static sf::ConvexShape makeRoundedRect(float w, float h, float r) {
    const int SEG = 8;
    if (r > w / 2.f) r = w / 2.f;
    if (r > h / 2.f) r = h / 2.f;

    sf::ConvexShape shape;
    shape.setPointCount(4 * (SEG + 1));

    float cx[4] = { r, w - r, w - r, r };            // Pusat busur tiap pojok
    float cy[4] = { r, r, h - r, h - r };
    float startAngle[4] = { 180.f, 270.f, 0.f, 90.f };

    int n = 0;
    for (int c = 0; c < 4; c++) {
        for (int i = 0; i <= SEG; i++) {
            float a = (startAngle[c] + 90.f * i / SEG) * PI / 180.f;
            shape.setPoint(n++, sf::Vector2f(cx[c] + r * std::cos(a), cy[c] + r * std::sin(a)));
        }
    }
    return shape;
}

// Menggambar kotak bersudut membulat dengan garis tepi
static void drawRoundedBox(sf::RenderTarget& target, const sf::FloatRect& r, float radius,
                           sf::Color fill, sf::Color outline, float thickness) {
    sf::ConvexShape shape = makeRoundedRect(r.width, r.height, radius);
    shape.setPosition(r.left, r.top);
    shape.setFillColor(fill);
    if (thickness > 0.f) {
        shape.setOutlineThickness(thickness);
        shape.setOutlineColor(outline);
    }
    target.draw(shape);
}

// Menggambar titik bulat
static void drawDot(sf::RenderTarget& target, sf::Vector2f p, float radius, sf::Color color) {
    std::size_t points = (std::size_t)(radius * 1.5f) + 12;   // Lingkaran besar butuh lebih banyak titik
    if (points > 60) points = 60;
    sf::CircleShape dot(radius, points);
    dot.setOrigin(radius, radius);
    dot.setPosition(p);
    dot.setFillColor(color);
    target.draw(dot);
}

// Menggambar garis tebal dari titik a ke titik b
static void drawThickLine(sf::RenderTarget& target, sf::Vector2f a, sf::Vector2f b,
                          float thickness, sf::Color color) {
    float dx = b.x - a.x;
    float dy = b.y - a.y;
    float len = std::sqrt(dx * dx + dy * dy);
    if (len < 0.01f) return;

    sf::RectangleShape line(sf::Vector2f(len, thickness));
    line.setOrigin(0.f, thickness / 2.f);
    line.setPosition(a);
    line.setRotation(std::atan2(dy, dx) * 180.f / PI);
    line.setFillColor(color);
    target.draw(line);
}

// Menggambar rangkaian garis (koordinat xy berpasangan, diskalakan s dan digeser ox, oy)
static void drawPoly(sf::RenderTarget& target, float ox, float oy, float s,
                     const float* xy, int count, float thickness, sf::Color color, bool closed) {
    for (int i = 0; i < count; i++) {
        int j = i + 1;
        if (j >= count) {
            if (!closed) break;
            j = 0;
        }
        sf::Vector2f a(ox + xy[i * 2] * s, oy + xy[i * 2 + 1] * s);
        sf::Vector2f b(ox + xy[j * 2] * s, oy + xy[j * 2 + 1] * s);
        drawThickLine(target, a, b, thickness, color);
    }
    for (int i = 0; i < count; i++)   // Ujung bulat agar sambungan garis halus
        drawDot(target, sf::Vector2f(ox + xy[i * 2] * s, oy + xy[i * 2 + 1] * s), thickness / 2.f, color);
}

// Pointer ke gambar yang dimuat GameUI (NULL = gambar gagal dimuat, tidak digambar)
static const sf::Texture* g_pawTex = NULL;
static const sf::Texture* g_catTex = NULL;
static const sf::Texture* g_decoTex = NULL;

// Menggambar gambar dengan titik tengah di (cx, cy) dan sisi terpanjang = side
static void drawImageCentered(sf::RenderTarget& target, const sf::Texture& tex,
                              float cx, float cy, float side) {
    sf::Vector2u sz = tex.getSize();
    float longest = (float)(sz.x > sz.y ? sz.x : sz.y);
    sf::Sprite sprite(tex);
    sprite.setOrigin(sz.x / 2.f, sz.y / 2.f);
    sprite.setScale(side / longest, side / longest);
    sprite.setPosition(cx, cy);
    target.draw(sprite);
}

// Menggambar jejak kaki dari gambar paw.png (size = sisi terpanjang gambar)
static void drawPaw(sf::RenderTarget& target, float cx, float cy, float size) {
    if (g_pawTex) drawImageCentered(target, *g_pawTex, cx, cy, size);
}

static const float LINE_XY[] = { -13.f, 0.f,  13.f, 0.f };

// Bola hiasan dengan kilau kecil
static void drawDecoBall(sf::RenderTarget& target, float x, float y, float r, sf::Color color) {
    drawDot(target, sf::Vector2f(x + 1.f, y + 2.f), r, sf::Color(90, 60, 40, 60));   // Bayangan
    drawDot(target, sf::Vector2f(x, y), r, color);
    drawDot(target, sf::Vector2f(x - r * 0.35f, y - r * 0.35f), r * 0.24f, sf::Color(255, 255, 255, 170));
}

// =====================================================
//  GameUI: dasar
// =====================================================
GameUI::GameUI() : fontLoaded(false), boldLoaded(false), screenW(1280.f), screenH(720.f),
                   bgImageLoaded(false), gameMenuOpen(false), activeField(0) {
    // Mencoba font dari folder assets dulu, lalu font bawaan Windows
    fontLoaded = font.loadFromFile("assets/font.ttf") ||
                 font.loadFromFile("C:/Windows/Fonts/arial.ttf");

    // Font tebal (jika tidak ada, teks tebal dibuat dari font biasa)
    boldLoaded = fontBold.loadFromFile("assets/font_bold.ttf") ||
                 fontBold.loadFromFile("C:/Windows/Fonts/arialbd.ttf");

    loadImages();   // Memuat gambar dari folder assets

    for (int i = 0; i < 2; i++)
        fieldBounds[i] = sf::FloatRect(0.f, 0.f, 0.f, 0.f);

    menuButton = makeButton(0.f, 0.f, 0.f, 0.f, "");
    menuPanel = sf::FloatRect(0.f, 0.f, 0.f, 0.f);
}

// Memuat gambar dari folder assets. Nama gambar yang gagal dimuat dicatat di missingImages.
void GameUI::loadImages() {
    missingImages.clear();

    bgImageLoaded = bgImage.loadFromFile("assets/background.png");
    if (bgImageLoaded) bgImage.setSmooth(true);
    else missingImages += "background.png ";

    if (catImage.loadFromFile("assets/cat.png")) {
        catImage.setSmooth(true);
        g_catTex = &catImage;
    } else missingImages += "cat.png ";

    if (pawImage.loadFromFile("assets/paw.png")) {
        pawImage.setSmooth(true);
        g_pawTex = &pawImage;
    } else missingImages += "paw.png ";

    if (decoImage.loadFromFile("assets/deco_menu.png")) {
        decoImage.setSmooth(true);
        g_decoTex = &decoImage;
    } else missingImages += "deco_menu.png ";
}

// =====================================================
//  BANTUAN MENGGAMBAR TEKS
// =====================================================
sf::Text GameUI::makeText(const std::string& str, unsigned size, sf::Color color,
                          bool bold, float maxWidth) const {
    const sf::Font& f = (bold && boldLoaded) ? fontBold : font;
    sf::Text text(sf::String::fromUtf8(str.begin(), str.end()), f, size);
    if (bold && !boldLoaded) text.setStyle(sf::Text::Bold);   // Tebal buatan jika font tebal tidak ada
    text.setFillColor(color);

    // Teks dikecilkan otomatis jika terlalu lebar
    if (maxWidth > 0.f) {
        while (text.getCharacterSize() > 10 && text.getLocalBounds().width > maxWidth)
            text.setCharacterSize(text.getCharacterSize() - 1);
    }
    return text;
}

void GameUI::drawCenteredText(sf::RenderTarget& target, const std::string& str,
                              float centerX, float centerY, unsigned size, sf::Color color,
                              bool bold, float maxWidth) {
    if (!fontLoaded) return; // Tanpa font, teks dilewati

    sf::Text text = makeText(str, size, color, bold, maxWidth);
    sf::FloatRect b = text.getLocalBounds();
    text.setOrigin(b.left + b.width / 2.f, b.top + b.height / 2.f); // Titik acuan di tengah teks
    text.setPosition(centerX, centerY);
    target.draw(text);
}

void GameUI::drawLeftText(sf::RenderTarget& target, const std::string& str,
                          float x, float centerY, unsigned size, sf::Color color,
                          bool bold, float maxWidth) {
    if (!fontLoaded) return;

    sf::Text text = makeText(str, size, color, bold, maxWidth);
    sf::FloatRect b = text.getLocalBounds();
    text.setOrigin(0.f, b.top + b.height / 2.f); // Rata kiri, tengah secara vertikal
    text.setPosition(x, centerY);
    target.draw(text);
}

void GameUI::drawRightText(sf::RenderTarget& target, const std::string& str,
                           float rightX, float centerY, unsigned size, sf::Color color,
                           bool bold, float maxWidth) {
    if (!fontLoaded) return;

    sf::Text text = makeText(str, size, color, bold, maxWidth);
    sf::FloatRect b = text.getLocalBounds();
    text.setOrigin(b.left + b.width, b.top + b.height / 2.f); // Rata kanan, tengah secara vertikal
    text.setPosition(rightX, centerY);
    target.draw(text);
}

// =====================================================
//  BANTUAN TOMBOL
// =====================================================
void GameUI::setHover(std::vector<Button>& list, sf::Vector2f mouse) {
    for (size_t i = 0; i < list.size(); i++)
        list[i].isHovered = list[i].bounds.contains(mouse); // true jika mouse di atas tombol
}

int GameUI::clickedIn(const std::vector<Button>& list, sf::Vector2f mouse) {
    for (size_t i = 0; i < list.size(); i++)
        if (list[i].bounds.contains(mouse))
            return (int)i; // Mengembalikan nomor tombol yang diklik
    return -1;             // Tidak ada tombol yang diklik
}

Button GameUI::makeButton(float x, float y, float w, float h, const std::string& label) {
    Button b;
    b.bounds = sf::FloatRect(x, y, w, h);
    b.label = label;
    b.isHovered = false;
    return b;
}

static sf::Color labelColor(const std::string& label) {
    if (label == "PLAY" || label == "PLAY AGAIN" || label == "ON") return COL_GREEN;
    if (label == "EXIT" || label == "OFF") return COL_RED;
    return COL_BROWN;
}

void GameUI::drawButton(sf::RenderTarget& target, const Button& b, bool paw,
                        unsigned textSize, float radius) {
    const sf::FloatRect& r = b.bounds;

    // Bayangan di bawah tombol
    drawRoundedBox(target, sf::FloatRect(r.left, r.top + 3.f, r.width, r.height), radius,
                   sf::Color(70, 45, 30, 90), sf::Color::Transparent, 0.f);

    // Badan tombol: berubah warna saat disorot
    drawRoundedBox(target, r, radius,
                   b.isHovered ? COL_BTN_HOVER : COL_BTN,
                   b.isHovered ? COL_OUTLINE_HOVER : COL_OUTLINE, 2.f);

    float cy = r.top + r.height / 2.f;
    float textShift = 0.f;

    // Jejak kaki di sisi kiri tombol
    if (paw) {
        float px = r.left + r.height * 0.52f;
        drawDot(target, sf::Vector2f(px, cy), r.height * 0.30f, COL_HALO);
        drawPaw(target, px, cy, r.height * 0.42f);
        if (r.width < 200.f) textShift = 7.f;   // Tombol sempit: teks digeser agar tidak menimpa jejak kaki
    }

    drawCenteredText(target, b.label, r.left + r.width / 2.f + textShift, cy - 1.f,
                     textSize, labelColor(b.label), true);
}

// =====================================================
//  JUDUL HALAMAN (teks cokelat di tengah + kucing di kanannya)
// =====================================================
void GameUI::drawTitle(sf::RenderTarget& target, const std::string& text,
                       float centerY, unsigned size) {
    float cx = screenW / 2.f;
    sf::Text probe = makeText(text, size, COL_BROWN, true, 0.f);
    float w = probe.getLocalBounds().width;

    drawCenteredText(target, text, cx + 2.f, centerY + 2.f, size, sf::Color(232, 205, 185), true); // Bayangan lembut
    drawCenteredText(target, text, cx, centerY, size, COL_BROWN, true);

    if (g_catTex) {
        // Gambar kucing: lebar 125 px, di kanan judul (posisi sama dengan kucing vektor lama)
        sf::Vector2u sz = g_catTex->getSize();
        float scale = 125.f / (float)sz.x;
        sf::Sprite cat(*g_catTex);
        cat.setScale(scale, scale);
        cat.setPosition(cx + w / 2.f + 13.f, centerY - 41.f);
        target.draw(cat);
    }
}

// =====================================================
//  LATAR
// =====================================================
void GameUI::setupBackground(float windowW, float windowH) {
    screenW = windowW;
    screenH = windowH;
}

void GameUI::drawBackground(sf::RenderWindow& window) {
    if (bgImageLoaded) {
        sf::Vector2u sz = bgImage.getSize();
        sf::Sprite background(bgImage);
        background.setScale(screenW / (float)sz.x, screenH / (float)sz.y);   // Menyesuaikan ukuran layar
        window.draw(background);
    } else {
        sf::RectangleShape background(sf::Vector2f(screenW, screenH));       // Gambar hilang: latar krem polos
        background.setFillColor(COL_BG);
        window.draw(background);
    }

    // Peringatan jika ada gambar yang tidak ditemukan
    if (!missingImages.empty())
        drawCenteredText(window, "Gambar tidak ditemukan di folder assets: " + missingImages,
                         screenW / 2.f, screenH - 14.f, 14, COL_RED, true);
}

// =====================================================
//  MENU UTAMA
// =====================================================
void GameUI::setupMainMenu(float windowW, float windowH) {
    screenW = windowW;
    screenH = windowH;
    menuButtons.clear();

    const char* labels[MENU_BUTTON_COUNT] = { "PLAY", "HOW TO PLAY", "SETTING", "EXIT" };
    const float w = 340.f;
    const float h = 70.f;
    float x = (windowW - w) / 2.f;      // Tombol berada di tengah layar
    float startY = windowH * 0.314f;    // Tombol pertama
    float pitch = windowH * 0.1264f;    // Jarak antar tombol

    for (int i = 0; i < MENU_BUTTON_COUNT; i++)
        menuButtons.push_back(makeButton(x, startY + i * pitch, w, h, labels[i]));
}

void GameUI::updateMenuHover(sf::Vector2f mouse) { setHover(menuButtons, mouse); }

int GameUI::getClickedMenuButton(sf::Vector2f mouse) const { return clickedIn(menuButtons, mouse); }

// Hiasan kiri bawah: stik dan bola-bola yang berserakan (dari deco_menu.png)
void GameUI::drawMenuDecoration(sf::RenderTarget& target) {
    if (!g_decoTex) return;

    // Gambar stik dan bola: ujung stik berada di (129, 383)
    const float scale = 0.573f;
    sf::Sprite deco(*g_decoTex);
    deco.setScale(scale, scale);
    deco.setPosition(129.f - 73.f * scale, 383.f - 8.f * scale);
    target.draw(deco);
}

void GameUI::drawMainMenu(sf::RenderWindow& window) {
    float cx = screenW / 2.f;

    drawBackground(window);
    drawMenuDecoration(window);

    // Judul dan subjudul
    drawTitle(window, "SIMULASIBILLIARD", screenH * 0.118f, 42);
    drawCenteredText(window, "Local Multiplayer " BULLET " Billiard Simulation", cx, screenH * 0.226f,
                     18, COL_BROWN_SOFT, false);

    // Tombol-tombol menu
    for (size_t i = 0; i < menuButtons.size(); i++)
        drawButton(window, menuButtons[i], true, 24);

    // Keterangan di bagian bawah layar
    drawCenteredText(window, "Kelompok 6 " BULLET " DPBO", cx, screenH * 0.862f, 16, COL_BROWN_SOFT, false);
}

// =====================================================
//  HALAMAN INPUT NAMA
// =====================================================
void GameUI::setupNameInput(float windowW, float windowH) {
    screenW = windowW;
    screenH = windowH;

    // Dua kolom nama berdampingan, berada di tengah layar
    const float fieldW = 336.f;
    const float fieldH = 70.f;
    const float gap = 88.f;
    float left = windowW / 2.f - gap / 2.f - fieldW;
    float top = windowH * 0.296f;
    fieldBounds[0] = sf::FloatRect(left, top, fieldW, fieldH);
    fieldBounds[1] = sf::FloatRect(left + fieldW + gap, top, fieldW, fieldH);

    // Dua tombol bertumpuk: Start dan Back
    nameButtons.clear();
    const char* labels[NAME_BTN_COUNT] = { "START", "BACK" };
    const float w = 338.f;
    const float h = 70.f;
    float x = (windowW - w) / 2.f;
    float startY = windowH * 0.513f;
    float pitch = windowH * 0.1417f;
    for (int i = 0; i < NAME_BTN_COUNT; i++)
        nameButtons.push_back(makeButton(x, startY + i * pitch, w, h, labels[i]));
}

void GameUI::beginNameInput() {
    playerNames[0].clear(); // Mengosongkan nama pemain 1
    playerNames[1].clear(); // Mengosongkan nama pemain 2
    activeField = 0;        // Kolom pertama aktif
    errorMessage.clear();   // Menghapus pesan kesalahan lama
    cursorClock.restart();  // Kursor mulai berkedip dari awal
}

void GameUI::updateNameHover(sf::Vector2f mouse) { setHover(nameButtons, mouse); }

void GameUI::typeCharacter(sf::Uint32 unicode) {
    std::string& name = playerNames[activeField]; // Nama pada kolom yang aktif

    if (unicode == 8) { // Backspace
        if (!name.empty()) {
            name.erase(name.size() - 1, 1); // Menghapus satu karakter terakhir
            errorMessage.clear();
        }
    } else if (unicode >= 32 && unicode <= 126) { // Karakter yang bisa dicetak
        if (name.size() < MAX_NAME_LENGTH) {
            name += static_cast<char>(unicode); // Menambah karakter
            errorMessage.clear();
        }
    }
    // Tombol lain (Enter, Tab, dan sebagainya) diabaikan di sini
}

void GameUI::switchField() {
    setActiveField(1 - activeField); // Berpindah antara kolom 0 dan 1
}

void GameUI::setActiveField(int index) {
    if (index < 0 || index > 1) return;
    activeField = index;
    cursorClock.restart(); // Kursor langsung terlihat di kolom baru
}

int GameUI::getActiveField() const { return activeField; }

int GameUI::handleNameClick(sf::Vector2f mouse) {
    for (int i = 0; i < 2; i++)
        if (fieldBounds[i].contains(mouse)) {
            setActiveField(i); // Klik pada kolom: kolom itu jadi aktif
            return -1;
        }

    return clickedIn(nameButtons, mouse); // Klik pada tombol: mengembalikan nomor tombol
}

bool GameUI::validateNames() {
    playerNames[0] = trimSpaces(playerNames[0]); // Membuang spasi di awal dan akhir
    playerNames[1] = trimSpaces(playerNames[1]);

    if (playerNames[0].empty()) {
        errorMessage = "Nama Pemain 1 belum diisi";
        setActiveField(0);
        return false;
    }
    if (playerNames[1].empty()) {
        errorMessage = "Nama Pemain 2 belum diisi";
        setActiveField(1);
        return false;
    }
    if (playerNames[0] == playerNames[1]) {
        errorMessage = "Nama kedua pemain tidak boleh sama";
        setActiveField(1);
        return false;
    }

    errorMessage.clear();
    return true; // Nama sudah valid
}

std::string GameUI::getPlayerName(int index) const {
    if (index < 0 || index > 1) return "";
    return playerNames[index];
}

void GameUI::drawNameInput(sf::RenderWindow& window) {
    float cx = screenW / 2.f;

    drawBackground(window);
    drawTitle(window, "MASUKKAN NAMA PEMAIN", screenH * 0.11f, 36);

    // Kursor berkedip: terlihat 0,5 detik, hilang 0,5 detik
    bool cursorOn = (cursorClock.getElapsedTime().asMilliseconds() % 1000) < 500;

    // Dua kolom nama
    for (int i = 0; i < 2; i++) {
        const sf::FloatRect& f = fieldBounds[i];
        bool active = (i == activeField);

        // Label di atas kolom
        std::string label = (i == 0) ? "PEMAIN 1" : "PEMAIN 2";
        drawLeftText(window, label, f.left + 2.f, f.top - 26.f, 20, COL_BROWN, true);

        // Kotak kolom: garis merah bata tebal saat aktif
        drawRoundedBox(window, sf::FloatRect(f.left, f.top + 2.f, f.width, f.height), 10.f,
                       sf::Color(70, 45, 30, 45), sf::Color::Transparent, 0.f);
        drawRoundedBox(window, f, 10.f, COL_PANEL,
                       active ? COL_ACCENT : sf::Color(110, 75, 52), active ? 3.f : 2.f);

        // Isi kolom
        float textY = f.top + f.height / 2.f - 1.f;
        if (playerNames[i].empty() && !active) {
            std::string hint = std::string("Ketik nama pemain ") + (i == 0 ? "1" : "2") + "....";
            drawLeftText(window, hint, f.left + 18.f, textY, 18, sf::Color(120, 98, 84), false);
        } else {
            std::string shown = playerNames[i];
            if (active && cursorOn) shown += "|"; // Menambah kursor
            drawLeftText(window, shown, f.left + 18.f, textY, 26, COL_BROWN, true, f.width - 36.f);
        }
    }

    // Tombol Start dan Back
    for (size_t i = 0; i < nameButtons.size(); i++)
        drawButton(window, nameButtons[i], true, 24);

    // Keterangan di bawah: berubah merah jika ada kesalahan
    float noteY = screenH * 0.832f;
    if (!errorMessage.empty())
        drawCenteredText(window, errorMessage, cx, noteY, 17, COL_RED, true);
    else
        drawCenteredText(window, "Kedua nama wajib diisi sebelum mulai.", cx, noteY, 15, COL_BROWN_SOFT, false);
}

void GameUI::setupGameHud() {
    gameButtons.clear();
    gameMenuOpen = false;

    const float margin = 18.f;
    const float btn = 58.f;
    menuButton = makeButton(margin, margin, btn, btn, "");

    const char* labels[GAME_BTN_COUNT] = { "SETTING", "PAUSE", "RESTART", "MAIN MENU" };
    const float itemW = 150.f;
    const float itemH = 46.f;
    const float gap = 8.f;
    const float pad = 10.f;
    menuPanel = sf::FloatRect(margin, margin + btn + 8.f, itemW + 2.f * pad,
                              GAME_BTN_COUNT * itemH + (GAME_BTN_COUNT - 1) * gap + 2.f * pad);

    for (int i = 0; i < GAME_BTN_COUNT; i++)
        gameButtons.push_back(makeButton(menuPanel.left + pad, menuPanel.top + pad + i * (itemH + gap),
                                         itemW, itemH, labels[i]));
}

void GameUI::toggleGameMenu() { gameMenuOpen = !gameMenuOpen; }

void GameUI::closeGameMenu() {
    gameMenuOpen = false;
    for (size_t i = 0; i < gameButtons.size(); i++)
        gameButtons[i].isHovered = false;
}

bool GameUI::isGameMenuOpen() const { return gameMenuOpen; }

void GameUI::updateGameHover(sf::Vector2f mouse) {
    menuButton.isHovered = menuButton.bounds.contains(mouse);
    if (gameMenuOpen) setHover(gameButtons, mouse);
}

int GameUI::getClickedGameButton(sf::Vector2f mouse) const {
    if (menuButton.bounds.contains(mouse)) return GAME_BTN_MENU;
    if (gameMenuOpen) return clickedIn(gameButtons, mouse);
    return -1;
}

void GameUI::setPaused(bool paused) {
    if (gameButtons.size() > (size_t)GAME_BTN_PAUSE)
        gameButtons[GAME_BTN_PAUSE].label = paused ? "RESUME" : "PAUSE";
}

void GameUI::drawGameHud(sf::RenderWindow& window) {
    const sf::FloatRect& r = menuButton.bounds;
    bool lit = menuButton.isHovered || gameMenuOpen;

    drawRoundedBox(window, sf::FloatRect(r.left, r.top + 3.f, r.width, r.height), 16.f,
                   sf::Color(70, 45, 30, 90), sf::Color::Transparent, 0.f);
    drawRoundedBox(window, r, 16.f,
                   lit ? COL_BTN_HOVER : COL_BTN,
                   lit ? COL_OUTLINE_HOVER : COL_OUTLINE, 2.f);

    float cx = r.left + r.width / 2.f;
    float cy = r.top + r.height / 2.f;
    for (int i = -1; i <= 1; i++)
        drawPoly(window, cx, cy + i * 10.f, 1.f, LINE_XY, 2, 4.f, COL_BROWN, false);

    if (!gameMenuOpen) return;

    drawRoundedBox(window, sf::FloatRect(menuPanel.left, menuPanel.top + 4.f, menuPanel.width, menuPanel.height), 14.f,
                   sf::Color(40, 25, 15, 90), sf::Color::Transparent, 0.f);
    drawRoundedBox(window, menuPanel, 14.f, COL_PANEL, COL_OUTLINE, 2.f);
    for (size_t i = 0; i < gameButtons.size(); i++)
        drawButton(window, gameButtons[i], true, 15, 12.f);
}

// Hasil pukulan terakhir, di kanan power bar
void GameUI::drawTurnInfo(sf::RenderWindow& window, const std::string& playerName,
                          const std::string& message, sf::Color messageColor) {
    (void)playerName; // Nama pemain yang giliran sudah tampil di papan skor
    if (message.empty()) return;

    drawRightText(window, message, screenW - 110.f, 95.f, 16, messageColor, true, 300.f);
}

// Menggambar segitiga berwarna
static void drawTriangle(sf::RenderTarget& target, sf::Vector2f a, sf::Vector2f b,
                         sf::Vector2f c, sf::Color color) {
    sf::ConvexShape tri;
    tri.setPointCount(3);
    tri.setPoint(0, a);
    tri.setPoint(1, b);
    tri.setPoint(2, c);
    tri.setFillColor(color);
    target.draw(tri);
}

// Menggambar wajah kucing untuk foto profil. (cx, cy) = pusat foto, size = lebar foto
static void drawCatFace(sf::RenderTarget& target, float cx, float cy, float size,
                        sf::Color fur, sf::Color furDark, sf::Color muzzle,
                        bool awake, bool stripes, bool tongue) {
    float s = size / 64.f;                 // Semua ukuran di bawah dihitung untuk foto 64 px
    sf::Color pink(240, 150, 160);

    // Telinga dan bagian dalam telinga
    drawTriangle(target, sf::Vector2f(cx - 21.f * s, cy - 4.f * s), sf::Vector2f(cx - 19.f * s, cy - 27.f * s),
                 sf::Vector2f(cx - 4.f * s, cy - 15.f * s), fur);
    drawTriangle(target, sf::Vector2f(cx + 21.f * s, cy - 4.f * s), sf::Vector2f(cx + 19.f * s, cy - 27.f * s),
                 sf::Vector2f(cx + 4.f * s, cy - 15.f * s), fur);
    drawTriangle(target, sf::Vector2f(cx - 18.f * s, cy - 6.f * s), sf::Vector2f(cx - 17.f * s, cy - 21.f * s),
                 sf::Vector2f(cx - 8.f * s, cy - 14.f * s), pink);
    drawTriangle(target, sf::Vector2f(cx + 18.f * s, cy - 6.f * s), sf::Vector2f(cx + 17.f * s, cy - 21.f * s),
                 sf::Vector2f(cx + 8.f * s, cy - 14.f * s), pink);

    // Kepala (dengan garis tepi lebih gelap)
    drawDot(target, sf::Vector2f(cx, cy + 5.f * s), 22.5f * s, furDark);
    drawDot(target, sf::Vector2f(cx, cy + 5.f * s), 21.f * s, fur);

    // Belang di dahi
    if (stripes) {
        for (int i = -1; i <= 1; i++)
            drawThickLine(target, sf::Vector2f(cx + i * 5.f * s, cy - 12.f * s),
                          sf::Vector2f(cx + i * 5.f * s, cy - 8.f * s), 1.8f * s, furDark);
    }

    // Pipi (dua lingkaran terang)
    drawDot(target, sf::Vector2f(cx - 4.5f * s, cy + 15.f * s), 6.5f * s, muzzle);
    drawDot(target, sf::Vector2f(cx + 4.5f * s, cy + 15.f * s), 6.5f * s, muzzle);

    // Mata: terbuka jika sedang giliran, terpejam jika menunggu
    static const float closedEye[] = { -4.5f, 0.f,  0.f, 2.8f,  4.5f, 0.f };
    for (int i = 0; i < 2; i++) {
        float ex = (i == 0) ? -9.f : 9.f;
        if (awake) {
            drawDot(target, sf::Vector2f(cx + ex * s, cy + 1.f * s), 3.8f * s, sf::Color(30, 20, 20));
            drawDot(target, sf::Vector2f(cx + (ex + 1.2f) * s, cy - 0.2f * s), 1.3f * s, sf::Color::White);
        } else {
            drawPoly(target, cx + ex * s, cy, s, closedEye, 3, 1.8f * s, COL_INK, false);
        }
    }

    // Hidung dan mulut
    drawTriangle(target, sf::Vector2f(cx - 2.8f * s, cy + 8.5f * s), sf::Vector2f(cx + 2.8f * s, cy + 8.5f * s),
                 sf::Vector2f(cx, cy + 12.f * s), pink);
    drawThickLine(target, sf::Vector2f(cx, cy + 12.f * s), sf::Vector2f(cx, cy + 14.5f * s), 1.2f * s, COL_INK);
    drawThickLine(target, sf::Vector2f(cx, cy + 14.5f * s), sf::Vector2f(cx - 3.5f * s, cy + 17.f * s), 1.2f * s, COL_INK);
    drawThickLine(target, sf::Vector2f(cx, cy + 14.5f * s), sf::Vector2f(cx + 3.5f * s, cy + 17.f * s), 1.2f * s, COL_INK);

    // Lidah (opsional)
    if (tongue)
        drawDot(target, sf::Vector2f(cx + 3.5f * s, cy + 19.f * s), 2.6f * s, sf::Color(235, 110, 130));

    // Kumis
    drawThickLine(target, sf::Vector2f(cx - 13.f * s, cy + 12.f * s), sf::Vector2f(cx - 26.f * s, cy + 9.5f * s), 1.1f * s, COL_BROWN_SOFT);
    drawThickLine(target, sf::Vector2f(cx - 13.f * s, cy + 15.5f * s), sf::Vector2f(cx - 26.f * s, cy + 17.f * s), 1.1f * s, COL_BROWN_SOFT);
    drawThickLine(target, sf::Vector2f(cx + 13.f * s, cy + 12.f * s), sf::Vector2f(cx + 26.f * s, cy + 9.5f * s), 1.1f * s, COL_BROWN_SOFT);
    drawThickLine(target, sf::Vector2f(cx + 13.f * s, cy + 15.5f * s), sf::Vector2f(cx + 26.f * s, cy + 17.f * s), 1.1f * s, COL_BROWN_SOFT);
}

// Foto profil kucing: kotak membulat + wajah kucing
static void drawCatAvatar(sf::RenderTarget& target, const sf::FloatRect& r, bool active,
                          sf::Color bg, sf::Color fur, sf::Color furDark, sf::Color muzzle,
                          bool stripes, bool tongue) {
    // Bayangan
    drawRoundedBox(target, sf::FloatRect(r.left, r.top + 3.f, r.width, r.height), 12.f,
                   sf::Color(70, 45, 30, 60), sf::Color::Transparent, 0.f);

    // Kotak foto: bingkai merah bata tebal untuk pemain yang sedang giliran
    drawRoundedBox(target, r, 12.f, bg, active ? COL_ACCENT : COL_OUTLINE, active ? 4.f : 2.f);

    // Wajah kucing
    drawCatFace(target, r.left + r.width / 2.f, r.top + r.height / 2.f + 2.f, r.width,
                fur, furDark, muzzle, active, stripes, tongue);

    // Pemain yang menunggu dibuat lebih pudar
    if (!active)
        drawRoundedBox(target, r, 12.f, sf::Color(249, 237, 228, 110), sf::Color::Transparent, 0.f);
}

// Satu lingkaran skor: berisi bola jika sudah dicetak, kosong jika belum
static void drawScoreDot(sf::RenderTarget& target, sf::Vector2f p, float r, bool filled, sf::Color color) {
    if (filled) {
        drawDecoBall(target, p.x, p.y, r, color);
    } else {
        drawDot(target, p, r, sf::Color(190, 160, 140));         // Cincin luar
        drawDot(target, p, r - 2.f, sf::Color(240, 226, 214));   // Bagian dalam kosong
    }
}

void GameUI::drawScoreboard(sf::RenderWindow& window,
                            const std::string& name1, int score1,
                            const std::string& name2, int score2,
                            int activePlayer,
                            const std::vector<sf::Color>& pocketed1,
                            const std::vector<sf::Color>& pocketed2) {
    const float cx = screenW / 2.f;
    const float top = 14.f;           // Tepi atas papan skor
    const float avatar = 64.f;        // Ukuran foto kucing
    const float gap = 14.f;           // Jarak antar bagian
    const float boxW = 170.f;         // Lebar kotak giliran

    // Posisi kotak giliran dan kedua foto
    sf::FloatRect turnBox(cx - boxW / 2.f, top, boxW, avatar);
    sf::FloatRect av1(turnBox.left - gap - avatar, top, avatar, avatar);
    sf::FloatRect av2(turnBox.left + boxW + gap, top, avatar, avatar);

    // Foto kucing: pemain 1 oranye belang, pemain 2 abu-abu
    drawCatAvatar(window, av1, activePlayer == 0, sf::Color(255, 216, 170),
                  sf::Color(232, 150, 70), sf::Color(190, 105, 45), sf::Color(252, 226, 190), true, false);
    drawCatAvatar(window, av2, activePlayer == 1, sf::Color(205, 222, 238),
                  sf::Color(150, 158, 175), sf::Color(105, 112, 130), sf::Color(226, 230, 238), false, true);

    // Kotak giliran di tengah (menggantikan timer)
    drawRoundedBox(window, sf::FloatRect(turnBox.left, turnBox.top + 3.f, turnBox.width, turnBox.height), 10.f,
                   sf::Color(70, 45, 30, 60), sf::Color::Transparent, 0.f);
    drawRoundedBox(window, turnBox, 10.f, sf::Color(251, 232, 220), sf::Color(150, 100, 70), 2.f);

    const std::string& turnName = (activePlayer == 0) ? name1 : name2;
    drawCenteredText(window, "GILIRAN", cx, top + 18.f, 13, COL_BROWN_SOFT, true);
    drawCenteredText(window, toUpper(turnName), cx, top + 43.f, 20, COL_ACCENT, true, boxW - 52.f);

    // Panah kecil yang menunjuk ke pemain yang sedang giliran
    float midY = top + avatar / 2.f;
    if (activePlayer == 0) {
        float ax = turnBox.left + 14.f;
        drawTriangle(window, sf::Vector2f(ax - 5.f, midY), sf::Vector2f(ax + 4.f, midY - 6.f),
                     sf::Vector2f(ax + 4.f, midY + 6.f), COL_ACCENT);
    } else {
        float ax = turnBox.left + boxW - 14.f;
        drawTriangle(window, sf::Vector2f(ax + 5.f, midY), sf::Vector2f(ax - 4.f, midY - 6.f),
                     sf::Vector2f(ax - 4.f, midY + 6.f), COL_ACCENT);
    }

    // Nama dan skor di samping foto (pemain 1 rata kanan, pemain 2 rata kiri)
    sf::Color color1 = (activePlayer == 0) ? COL_ACCENT : COL_BROWN;
    sf::Color color2 = (activePlayer == 1) ? COL_ACCENT : COL_BROWN;
    float nameY = top + 20.f;
    drawRightText(window, name1 + " " BULLET " Skor: " + numberText(score1),
                  av1.left - gap, nameY, 19, color1, true, 330.f);
    drawLeftText(window, name2 + " " BULLET " Skor: " + numberText(score2),
                 av2.left + av2.width + gap, nameY, 19, color2, true, 330.f);

    // Deret lingkaran skor (6 bola target), bertambah terisi mengikuti skor
    const int totalBalls = 6;
    const float dotR = 9.f;
    const float dotStep = 24.f;
    float rowY = top + 48.f;
    for (int k = 0; k < totalBalls; k++) {
        float x1 = av1.left - gap - dotR - k * dotStep;                 // Dari foto ke arah kiri
        float x2 = av2.left + av2.width + gap + dotR + k * dotStep;     // Dari foto ke arah kanan
        bool filled1 = k < (int)pocketed1.size();
        bool filled2 = k < (int)pocketed2.size();
        drawScoreDot(window, sf::Vector2f(x1, rowY), dotR, filled1, filled1 ? pocketed1[k] : sf::Color::White);
        drawScoreDot(window, sf::Vector2f(x2, rowY), dotR, filled2, filled2 ? pocketed2[k] : sf::Color::White);
    }
}

static sf::Color powerGradient(float t) {   // hijau -> kuning -> merah
    sf::Color a, b; float u;
    if (t < 0.5f) { a = sf::Color(90, 190, 100);  b = sf::Color(240, 205, 70); u = t / 0.5f; }
    else          { a = sf::Color(240, 205, 70);  b = sf::Color(210, 70, 60);  u = (t - 0.5f) / 0.5f; }
    return sf::Color((sf::Uint8)(a.r + (b.r - a.r) * u),
                     (sf::Uint8)(a.g + (b.g - a.g) * u),
                     (sf::Uint8)(a.b + (b.b - a.b) * u));
}

void GameUI::drawPowerBar(sf::RenderWindow& window, float ratio) {
    if (ratio < 0.f) ratio = 0.f;
    if (ratio > 1.f) ratio = 1.f;

    const float barX = 32.f, barY = 168.f, barW = 46.f, barH = 420.f;   // di kiri meja
    const float cx = barX + barW / 2.f;

    // Judul + jejak kaki di atas bar
    drawPaw(window, cx, barY - 38.f, 22.f);
    drawCenteredText(window, "POWER", cx, barY - 14.f, 14, COL_BROWN, true);

    // Bingkai bar
    drawRoundedBox(window, sf::FloatRect(barX, barY, barW, barH), 12.f, COL_PANEL, COL_OUTLINE, 2.f);

    // Isi bar: tumbuh dari atas ke bawah, warnanya bergradasi hijau -> kuning -> merah
    const float inX = barX + 5.f, inW = barW - 10.f, inTop = barY + 5.f, inH = barH - 10.f;
    const float fillH = inH * ratio;
	const int STRIPS = 28;
	sf::VertexArray va(sf::Quads);
	for (int i = 0; i < STRIPS; i++) {
	    float d0 = inH * i / STRIPS;              // jarak dari dasar bar
	    if (d0 >= fillH) break;
	    float d1 = inH * (i + 1) / STRIPS;
	    if (d1 > fillH) d1 = fillH;
	    sf::Color c0 = powerGradient(d0 / inH), c1 = powerGradient(d1 / inH);
	    float yBottom = inTop + inH - d0;         // sisi bawah strip
	    float yTop    = inTop + inH - d1;         // sisi atas strip
	    va.append(sf::Vertex(sf::Vector2f(inX,       yBottom), c0));
	    va.append(sf::Vertex(sf::Vector2f(inX + inW, yBottom), c0));
	    va.append(sf::Vertex(sf::Vector2f(inX + inW, yTop),    c1));
	    va.append(sf::Vertex(sf::Vector2f(inX,       yTop),    c1));
	}
	window.draw(va);

    // Garis skala 25%, 50%, 75%
    for (int i = 1; i <= 3; i++) {
        sf::RectangleShape tick(sf::Vector2f(inW, 2.f));
        tick.setPosition(inX, inTop + inH * i / 4.f - 1.f);
        tick.setFillColor(sf::Color(101, 67, 43, 120));
        window.draw(tick);
    }

    // Gagang bergambar jejak kaki, naik-turun mengikuti power
	float hy = inTop + inH - fillH;   // gagang naik saat power naik
    drawDot(window, sf::Vector2f(cx, hy), 19.f, COL_OUTLINE);
    drawDot(window, sf::Vector2f(cx, hy), 16.f, COL_BTN);
    drawPaw(window, cx, hy, 16.f);

    // Persen di bawah bar
    drawCenteredText(window, numberText((int)(ratio * 100.f + 0.5f)) + "%", cx, barY + barH + 24.f, 16, COL_BROWN, true);
}

// Panel kecil di tengah meja saat permainan dijeda
void GameUI::drawPausePanel(sf::RenderWindow& window, float centerX, float centerY) {
    sf::FloatRect panel(centerX - 190.f, centerY - 55.f, 380.f, 110.f);
    drawRoundedBox(window, sf::FloatRect(panel.left, panel.top + 4.f, panel.width, panel.height), 14.f,
                   sf::Color(40, 25, 15, 90), sf::Color::Transparent, 0.f);
    drawRoundedBox(window, panel, 14.f, sf::Color(255, 252, 248, 240), COL_OUTLINE, 2.f);
    drawCenteredText(window, "PAUSE", centerX, centerY - 14.f, 36, COL_BROWN, true);
    drawCenteredText(window, "Buka menu lalu klik RESUME (atau tekan P)", centerX, centerY + 28.f, 16, COL_BROWN_SOFT, false);
}

// =====================================================
//  LAYAR HASIL
// =====================================================
void GameUI::setupResultScreen(float windowW, float windowH) {
    screenW = windowW;
    screenH = windowH;
    resultButtons.clear();

    const char* labels[RESULT_BTN_COUNT] = { "PLAY AGAIN", "MAIN MENU" };
    const float w = 354.f;
    const float h = 68.f;
    float x = (windowW - w) / 2.f;
    float startY = windowH * 0.699f;
    float pitch = windowH * 0.1235f;
    for (int i = 0; i < RESULT_BTN_COUNT; i++)
        resultButtons.push_back(makeButton(x, startY + i * pitch, w, h, labels[i]));
}

void GameUI::updateResultHover(sf::Vector2f mouse) { setHover(resultButtons, mouse); }

int GameUI::getClickedResultButton(sf::Vector2f mouse) const { return clickedIn(resultButtons, mouse); }

void GameUI::drawResultScreen(sf::RenderWindow& window, const std::string& headline,
                              const std::string& name1, int score1, int shots1,
                              const std::string& name2, int score2, int shots2,
                              int winnerIndex) {
    (void)shots1;
    (void)shots2;
    float cx = screenW / 2.f;

    drawBackground(window);
    drawTitle(window, "PERTANDINGAN SELESAI", screenH * 0.118f, 36);

    // Kotak besar: pemenang atau seri
    sf::FloatRect headBox(cx - 352.f, screenH * 0.23f, 704.f, 98.f);
    drawRoundedBox(window, sf::FloatRect(headBox.left, headBox.top + 3.f, headBox.width, headBox.height), 8.f,
                   sf::Color(70, 45, 30, 60), sf::Color::Transparent, 0.f);
    drawRoundedBox(window, headBox, 8.f, COL_PANEL, sf::Color(40, 30, 25), 2.f);
    drawCenteredText(window, toUpper(headline), cx, headBox.top + headBox.height / 2.f, 30, COL_BROWN, true, 660.f);

    // Dua kotak skor berdampingan
    float boxW = 310.f;
    float boxH = 81.f;
    float boxTop = screenH * 0.511f;
    float leftX = cx - 53.f - boxW;
    float rightX = cx + 53.f;

    for (int i = 0; i < 2; i++) {
        float x = (i == 0) ? leftX : rightX;
        const std::string& name = (i == 0) ? name1 : name2;
        int score = (i == 0) ? score1 : score2;
        bool winner = (winnerIndex == i);

        drawCenteredText(window, (i == 0) ? "PEMAIN 1" : "PEMAIN 2", x + boxW / 2.f, boxTop - 31.f,
                         16, sf::Color(40, 28, 20), true);

        sf::FloatRect box(x, boxTop, boxW, boxH);
        drawRoundedBox(window, sf::FloatRect(box.left, box.top + 3.f, box.width, box.height), 8.f,
                       sf::Color(70, 45, 30, 60), sf::Color::Transparent, 0.f);
        drawRoundedBox(window, box, 8.f,
                       winner ? sf::Color(255, 241, 216) : COL_PANEL,
                       winner ? COL_ACCENT : sf::Color(40, 30, 25), winner ? 3.f : 2.f);
        drawCenteredText(window, name + " " BULLET " Skor: " + numberText(score), x + boxW / 2.f,
                         box.top + box.height / 2.f, 22, COL_BROWN, true, boxW - 24.f);
    }

    // Tombol Play Again dan Main Menu
    for (size_t i = 0; i < resultButtons.size(); i++)
        drawButton(window, resultButtons[i], false, 23);
}

// =====================================================
//  HALAMAN HOW TO PLAY
// =====================================================
void GameUI::setupHowTo(float windowW, float windowH) {
    screenW = windowW;
    screenH = windowH;
    howToButtons.clear();
    howToButtons.push_back(makeButton((windowW - 338.f) / 2.f, windowH * 0.83f, 338.f, 66.f, "BACK"));
}

void GameUI::updateHowToHover(sf::Vector2f mouse) { setHover(howToButtons, mouse); }

int GameUI::getClickedHowToButton(sf::Vector2f mouse) const { return clickedIn(howToButtons, mouse); }

void GameUI::drawHowTo(sf::RenderWindow& window) {
    float cx = screenW / 2.f;

    drawBackground(window);
    drawTitle(window, "HOW TO PLAY", screenH * 0.118f, 36);

    // Kotak berisi aturan main
    sf::FloatRect panel(cx - 390.f, screenH * 0.21f, 780.f, screenH * 0.57f);
    drawRoundedBox(window, sf::FloatRect(panel.left, panel.top + 3.f, panel.width, panel.height), 10.f,
                   sf::Color(70, 45, 30, 60), sf::Color::Transparent, 0.f);
    drawRoundedBox(window, panel, 10.f, COL_PANEL, sf::Color(40, 30, 25), 2.f);

    const int LINES = 7;
    const char* rules[LINES] = {
        "Arahkan mouse untuk membidik stik ke arah yang diinginkan.",
        "Isi power dengan tahan klik kiri, tarik mouse ke belakang, lalu lepaskan untuk memukul.",
        "Bola warna yang masuk lubang bernilai 1 poin dan pemain main lagi.",
        "Jika tidak ada bola yang masuk, giliran pindah ke pemain lawan.",
        "Bola putih masuk lubang = foul: tanpa poin, giliran pindah.",
        "Pertandingan selesai saat semua bola warna habis. Skor tertinggi menang.",
        "Pintasan: P = pause, R = ulang permainan, Esc = menu utama."
    };

    float rowH = (panel.height - 40.f) / LINES;
    for (int i = 0; i < LINES; i++) {
        float y = panel.top + 20.f + rowH * (i + 0.5f);
        drawDot(window, sf::Vector2f(panel.left + 48.f, y), 15.f, COL_HALO);
        drawPaw(window, panel.left + 48.f, y, 20.f);
        drawLeftText(window, rules[i], panel.left + 82.f, y, 19, COL_BROWN, false, panel.width - 120.f);
    }

    for (size_t i = 0; i < howToButtons.size(); i++)
        drawButton(window, howToButtons[i], true, 24);
}

// =====================================================
//  HALAMAN SETTING
// =====================================================
void GameUI::setupSetting(float windowW, float windowH) {
    screenW = windowW;
    screenH = windowH;
    volumeValue = 70;               // Volume awal yang ditampilkan
    settingButtons.clear();

    // Posisi baris-baris di dalam kotak pengaturan (sama dengan yang digambar di drawSetting)
    float panelTop = windowH * 0.215f;
    float right = windowW / 2.f + 310.f - 40.f;   // Tepi kanan area tombol di dalam kotak
    float rowMusic = panelTop + 62.f;
    float rowSfx = panelTop + 142.f;
    float rowVol = panelTop + 222.f;

    // Urutan harus sama dengan SettingButtonId
    settingButtons.push_back(makeButton(right - 160.f, rowMusic - 26.f, 160.f, 52.f, "ON"));   // Musik
    settingButtons.push_back(makeButton(right - 160.f, rowSfx - 26.f, 160.f, 52.f, "ON"));     // Efek suara
    settingButtons.push_back(makeButton(right - 220.f, rowVol - 26.f, 60.f, 52.f, "-"));       // Volume turun
    settingButtons.push_back(makeButton(right - 60.f, rowVol - 26.f, 60.f, 52.f, "+"));        // Volume naik
    settingButtons.push_back(makeButton((windowW - 338.f) / 2.f, windowH * 0.76f, 338.f, 70.f, "BACK"));
}

void GameUI::updateSettingHover(sf::Vector2f mouse) { setHover(settingButtons, mouse); }

int GameUI::getClickedSettingButton(sf::Vector2f mouse) const { return clickedIn(settingButtons, mouse); }

// Menampilkan pengaturan suara saat ini (tulisan ON / OFF dan angka volume)
void GameUI::setSoundSettings(bool musicOn, bool sfxOn, int volume) {
    if (settingButtons.size() > (size_t)SETTING_BTN_VOL_UP) {
        settingButtons[SETTING_BTN_MUSIC].label = musicOn ? "ON" : "OFF";
        settingButtons[SETTING_BTN_SFX].label = sfxOn ? "ON" : "OFF";
    }
    volumeValue = volume;
}

void GameUI::drawSetting(sf::RenderWindow& window) {
    float cx = screenW / 2.f;

    drawBackground(window);
    drawTitle(window, "SETTING", screenH * 0.118f, 36);

    // Kotak pengaturan suara
    sf::FloatRect panel(cx - 310.f, screenH * 0.215f, 620.f, 300.f);
    drawRoundedBox(window, sf::FloatRect(panel.left, panel.top + 3.f, panel.width, panel.height), 10.f,
                   sf::Color(70, 45, 30, 60), sf::Color::Transparent, 0.f);
    drawRoundedBox(window, panel, 10.f, COL_PANEL, sf::Color(40, 30, 25), 2.f);

    // Nama tiap pengaturan di sisi kiri
    float labelX = panel.left + 40.f;
    drawLeftText(window, "Musik", labelX, panel.top + 62.f, 24, COL_BROWN, true);
    drawLeftText(window, "Efek Suara", labelX, panel.top + 142.f, 24, COL_BROWN, true);
    drawLeftText(window, "Volume", labelX, panel.top + 222.f, 24, COL_BROWN, true);

    // Angka volume di antara tombol - dan +
    float right = panel.left + panel.width - 40.f;
    drawCenteredText(window, numberText(volumeValue) + "%", right - 110.f, panel.top + 222.f,
                     24, COL_BROWN, true);

    drawCenteredText(window, "Atur musik, efek suara, dan volume permainan.", cx,
                     panel.top + panel.height - 22.f, 15, COL_BROWN_SOFT, false);

    // Tombol-tombol
    if (settingButtons.size() > (size_t)SETTING_BTN_BACK) {
        drawButton(window, settingButtons[SETTING_BTN_MUSIC], false, 22);
        drawButton(window, settingButtons[SETTING_BTN_SFX], false, 22);
        drawButton(window, settingButtons[SETTING_BTN_VOL_DOWN], false, 28);
        drawButton(window, settingButtons[SETTING_BTN_VOL_UP], false, 28);
        drawButton(window, settingButtons[SETTING_BTN_BACK], true, 24);
    }
}
