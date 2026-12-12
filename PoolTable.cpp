#include "PoolTable.h"
#include <cmath>

static const float POCKET_RADIUS = 25.f;     // sesuai slide 8
static const float FRAME_THICKNESS = 44.f;   // tebal bingkai kayu (bantalan 18 px + 26 px kayu berukir)
static const float POCKET_RIM = 4.f;         // tebal bibir lubang
static const float WALL_BOUNCE = 0.98f;   // sebelumnya 0.9f
static const float CUSHION_THICKNESS = 18.f; // tebal bantalan (di antara bingkai kayu dan kain hijau)
static const float CUSHION_GAP = POCKET_RADIUS + POCKET_RIM + 4.f; // jarak awal bantalan dari titik tengah lubang

// Menggambar satu bantalan berbentuk trapesium.
// a dan b = ujung sisi dalam bantalan (menempel di tepi kain hijau), out = arah keluar meja (vektor satuan).
// Sisi luar (menempel di bingkai kayu) lebih panjang, sehingga ujungnya miring ke arah lubang.
static void drawCushion(sf::RenderWindow& window, sf::Vector2f a, sf::Vector2f b, sf::Vector2f out) {
    float dx = b.x - a.x;
    float dy = b.y - a.y;
    float len = std::sqrt(dx * dx + dy * dy);
    if (len < 1.f) return; // Terlalu pendek, tidak digambar

    sf::Vector2f d(dx / len, dy / len); // Arah sepanjang sisi bantalan
    float t = CUSHION_THICKNESS;
    sf::Vector2f outerA(a.x + out.x * t - d.x * t, a.y + out.y * t - d.y * t); // Ujung luar dekat a
    sf::Vector2f outerB(b.x + out.x * t + d.x * t, b.y + out.y * t + d.y * t); // Ujung luar dekat b

    // Badan bantalan: hijau lebih gelap dari kain, dengan garis tepi tipis
    sf::ConvexShape body(4);
    body.setPoint(0, a);
    body.setPoint(1, b);
    body.setPoint(2, outerB);
    body.setPoint(3, outerA);
    body.setFillColor(sf::Color(16, 86, 48));
    body.setOutlineThickness(-1.5f);
    body.setOutlineColor(sf::Color(8, 52, 28));
    window.draw(body);

    // Garis terang tipis di sisi dalam supaya terlihat seperti karet bantalan yang menonjol
    sf::ConvexShape shine(4);
    shine.setPoint(0, a);
    shine.setPoint(1, b);
    shine.setPoint(2, sf::Vector2f(b.x + out.x * 3.f, b.y + out.y * 3.f));
    shine.setPoint(3, sf::Vector2f(a.x + out.x * 3.f, a.y + out.y * 3.f));
    shine.setFillColor(sf::Color(46, 150, 92));
    window.draw(shine);
}

PoolTable::PoolTable(float x, float y, float w, float h)
    : position(x, y), width(w), height(h) // Mengatur posisi dan ukuran meja
{
    float midX = x + w / 2.f; // Menghitung posisi tengah meja secara horizontal
    float right = x + w;      // Menghitung posisi sisi kanan meja
    float bottom = y + h;     // Menghitung posisi sisi bawah meja

    // Menentukan posisi enam lubang pada meja
    sf::Vector2f centers[POCKET_COUNT] = {
        sf::Vector2f(x, y),          // Lubang pojok kiri atas
        sf::Vector2f(midX, y),       // Lubang tengah atas
        sf::Vector2f(right, y),      // Lubang pojok kanan atas
        sf::Vector2f(x, bottom),     // Lubang pojok kiri bawah
        sf::Vector2f(midX, bottom),  // Lubang tengah bawah
        sf::Vector2f(right, bottom) // Lubang pojok kanan bawah
    };

    for (int i = 0; i < POCKET_COUNT; i++) {
        pockets[i].center = centers[i]; // Menentukan titik tengah setiap lubang
        pockets[i].radius = POCKET_RADIUS; // Mengatur ukuran setiap lubang
    }
}
// =====================================================
//  BANTUAN MENGGAMBAR DESAIN MEJA
// =====================================================
static const float TABLE_PI = 3.14159265f;
static const float RAIL_MARGIN = 52.f;     // jarak ukiran rel dari titik tengah lubang
static const float PLATE_REACH = 36.f;     // seberapa jauh pelat perak sudut masuk ke arah meja

static sf::Color lerpColor(sf::Color a, sf::Color b, float t) {
    return sf::Color((sf::Uint8)(a.r + (b.r - a.r) * t),
                     (sf::Uint8)(a.g + (b.g - a.g) * t),
                     (sf::Uint8)(a.b + (b.b - a.b) * t));
}

// Kotak bersudut membulat (outline negatif = garis tepi di sisi dalam)
static void fillRound(sf::RenderWindow& window, float x, float y, float w, float h, float r,
                      sf::Color fill, sf::Color outline, float thickness) {
    const int SEG = 8;
    if (r > w / 2.f) r = w / 2.f;
    if (r > h / 2.f) r = h / 2.f;

    sf::ConvexShape shape;
    shape.setPointCount(4 * (SEG + 1));
    float cx[4] = { r, w - r, w - r, r };
    float cy[4] = { r, r, h - r, h - r };
    float startAngle[4] = { 180.f, 270.f, 0.f, 90.f };

    int n = 0;
    for (int c = 0; c < 4; c++) {
        for (int i = 0; i <= SEG; i++) {
            float a = (startAngle[c] + 90.f * i / SEG) * TABLE_PI / 180.f;
            shape.setPoint(n++, sf::Vector2f(cx[c] + r * std::cos(a), cy[c] + r * std::sin(a)));
        }
    }
    shape.setPosition(x, y);
    shape.setFillColor(fill);
    if (thickness != 0.f) {
        shape.setOutlineThickness(thickness);
        shape.setOutlineColor(outline);
    }
    window.draw(shape);
}

static void dotAt(sf::RenderWindow& window, sf::Vector2f p, float r, sf::Color color) {
    sf::CircleShape c(r, 28);
    c.setOrigin(r, r);
    c.setPosition(p);
    c.setFillColor(color);
    window.draw(c);
}

static void lineAt(sf::RenderWindow& window, sf::Vector2f a, sf::Vector2f b, float thickness, sf::Color color) {
    float dx = b.x - a.x;
    float dy = b.y - a.y;
    float len = std::sqrt(dx * dx + dy * dy);
    if (len < 0.01f) return;

    sf::RectangleShape line(sf::Vector2f(len, thickness));
    line.setOrigin(0.f, thickness / 2.f);
    line.setPosition(a);
    line.setRotation(std::atan2(dy, dx) * 180.f / TABLE_PI);
    line.setFillColor(color);
    window.draw(line);
}

// Paku perak bulat pada rel kayu
static void drawStud(sf::RenderWindow& window, sf::Vector2f p) {
    dotAt(window, sf::Vector2f(p.x + 0.8f, p.y + 1.2f), 6.4f, sf::Color(60, 34, 12, 120)); // bayangan
    dotAt(window, p, 6.f, sf::Color(92, 52, 18));                                          // cincin cokelat
    dotAt(window, p, 4.6f, sf::Color(196, 200, 208));                                      // badan perak
    dotAt(window, sf::Vector2f(p.x - 1.1f, p.y - 1.3f), 2.f, sf::Color(250, 251, 253));    // kilau
}

// Satu ruas rel kayu berukir: alur, serat kayu, ukiran kipas di kedua ujung, dan tiga paku.
// p0 dan p1 = titik tengah rel di awal dan akhir ruas.
static void drawRail(sf::RenderWindow& window, sf::Vector2f p0, sf::Vector2f p1) {
    float dx = p1.x - p0.x;
    float dy = p1.y - p0.y;
    float len = std::sqrt(dx * dx + dy * dy);
    if (len < 1.f) return;

    sf::Vector2f d(dx / len, dy / len);   // Arah sepanjang rel
    sf::Vector2f n(-d.y, d.x);            // Arah tegak lurus rel

    // Serat kayu di kiri-kanan alur
    sf::Color grain(140, 84, 28, 90);
    for (int k = -1; k <= 1; k += 2) {
        lineAt(window, p0 + d * (len * 0.03f) + n * (10.5f * k), p1 - d * (len * 0.06f) + n * (10.5f * k), 1.f, grain);
        lineAt(window, p0 + d * (len * 0.10f) + n * (8.8f * k), p0 + d * (len * 0.55f) + n * (8.8f * k), 1.f, grain);
    }

    // Alur tengah: garis gelap di tepi, isi cokelat keemasan, garis terang tipis
    lineAt(window, p0, p1, 16.f, sf::Color(70, 40, 14));
    lineAt(window, p0, p1, 13.f, sf::Color(170, 102, 34));
    lineAt(window, p0 + n * 5.2f, p1 + n * 5.2f, 1.2f, sf::Color(236, 190, 104, 200));
    lineAt(window, p0 - n * 5.2f, p1 - n * 5.2f, 1.2f, sf::Color(120, 70, 22, 200));

    // Ukiran kipas di kedua ujung alur
    for (int end = 0; end < 2; end++) {
        sf::Vector2f e = (end == 0) ? p0 : p1;
        sf::Vector2f dir = (end == 0) ? d : sf::Vector2f(-d.x, -d.y);
        for (int k = -2; k <= 2; k++)
            lineAt(window, e + dir * 4.f + n * (1.6f * k), e + dir * 15.f + n * (2.9f * k), 1.2f, sf::Color(66, 38, 14));
    }

    // Tiga paku perak
    const float fractions[3] = { 0.2f, 0.5f, 0.8f };
    for (int i = 0; i < 3; i++)
        drawStud(window, p0 + d * (len * fractions[i]));
}

// Pelat perak di pojok meja (x, y, w, h = kotak pelat)
static void drawCornerPlate(sf::RenderWindow& window, float x, float y, float w, float h, sf::Vector2f screw) {
    fillRound(window, x, y, w, h, 20.f, sf::Color(168, 173, 180), sf::Color(80, 84, 92), -2.f);
    fillRound(window, x + 4.f, y + 4.f, w - 8.f, h - 8.f, 16.f, sf::Color(198, 203, 210), sf::Color(232, 235, 240), -1.5f);
    dotAt(window, screw, 3.6f, sf::Color(104, 108, 116));
    dotAt(window, sf::Vector2f(screw.x - 0.8f, screw.y - 0.9f), 1.5f, sf::Color(242, 244, 247));
}

// Warna kain di satu titik: terang di tengah meja, makin gelap ke arah tepi (bentuk lonjong)
static sf::Color feltColorAt(float px, float py, float left, float top, float w, float h) {
    float dx = (px - (left + w / 2.f)) / (w / 2.f);
    float dy = (py - (top + h / 2.f)) / (h / 2.f);
    float d = std::sqrt(dx * dx + dy * dy) / 1.3f;
    if (d > 1.f) d = 1.f;
    return lerpColor(sf::Color(14, 96, 46), sf::Color(40, 180, 88), std::pow(1.f - d, 1.2f));
}

void PoolTable::draw(sf::RenderWindow& window) {
    float left = position.x;
    float right = position.x + width;
    float top = position.y;
    float bottom = position.y + height;
    float midX = position.x + width / 2.f;
    float F = FRAME_THICKNESS;

    // 1. Bayangan lembut di bawah meja
    fillRound(window, left - F, top - F + 7.f, width + 2.f * F, height + 2.f * F, 22.f,
              sf::Color(50, 30, 15, 70), sf::Color::Transparent, 0.f);

    // 2. Bingkai kayu keemasan dengan tepi gelap dan sisi terang
    fillRound(window, left - F, top - F, width + 2.f * F, height + 2.f * F, 22.f,
              sf::Color(198, 134, 48), sf::Color(56, 30, 12), -3.f);
    fillRound(window, left - F + 3.f, top - F + 3.f, width + 2.f * F - 6.f, height + 2.f * F - 6.f, 19.f,
              sf::Color::Transparent, sf::Color(242, 198, 110), -2.f);

    // 3. Rel kayu berukir + paku (dua ruas pada sisi panjang, satu ruas pada sisi pendek)
    float band = CUSHION_THICKNESS + (F - CUSHION_THICKNESS) / 2.f;   // jarak tengah rel dari tepi kain
    float m = RAIL_MARGIN;
    drawRail(window, sf::Vector2f(left + m, top - band),    sf::Vector2f(midX - m, top - band));
    drawRail(window, sf::Vector2f(midX + m, top - band),    sf::Vector2f(right - m, top - band));
    drawRail(window, sf::Vector2f(left + m, bottom + band), sf::Vector2f(midX - m, bottom + band));
    drawRail(window, sf::Vector2f(midX + m, bottom + band), sf::Vector2f(right - m, bottom + band));
    drawRail(window, sf::Vector2f(left - band, top + m),    sf::Vector2f(left - band, bottom - m));
    drawRail(window, sf::Vector2f(right + band, top + m),   sf::Vector2f(right + band, bottom - m));

    // 4. Pelat perak: empat pojok dan setengah lingkaran di lubang tengah
    float L = PLATE_REACH;
    drawCornerPlate(window, left - F, top - F, F + L, F + L, sf::Vector2f(left - F + 15.f, top - F + 15.f));
    drawCornerPlate(window, right - L, top - F, F + L, F + L, sf::Vector2f(right + F - 15.f, top - F + 15.f));
    drawCornerPlate(window, left - F, bottom - L, F + L, F + L, sf::Vector2f(left - F + 15.f, bottom + F - 15.f));
    drawCornerPlate(window, right - L, bottom - L, F + L, F + L, sf::Vector2f(right + F - 15.f, bottom + F - 15.f));

    float midR = POCKET_RADIUS + POCKET_RIM + 10.f;
    for (int i = 1; i <= 4; i += 3) {   // lubang tengah atas (1) dan tengah bawah (4)
        sf::Vector2f c = pockets[i].center;
        dotAt(window, c, midR, sf::Color(80, 84, 92));
        dotAt(window, c, midR - 2.f, sf::Color(168, 173, 180));
        dotAt(window, c, midR - 6.f, sf::Color(198, 203, 210));
    }

    // 5. Kain hijau dengan cahaya lebih terang di tengah: kisi kotak kecil, warna tiap titik
    //    dihitung dari jaraknya ke tengah meja, lalu dihaluskan otomatis oleh grafis
    const int NX = 50;
    const int NY = 25;
    sf::VertexArray felt(sf::Quads);
    for (int j = 0; j < NY; j++) {
        for (int i = 0; i < NX; i++) {
            float x0 = left + width * i / NX;
            float x1 = left + width * (i + 1) / NX;
            float y0 = top + height * j / NY;
            float y1 = top + height * (j + 1) / NY;
            felt.append(sf::Vertex(sf::Vector2f(x0, y0), feltColorAt(x0, y0, left, top, width, height)));
            felt.append(sf::Vertex(sf::Vector2f(x1, y0), feltColorAt(x1, y0, left, top, width, height)));
            felt.append(sf::Vertex(sf::Vector2f(x1, y1), feltColorAt(x1, y1, left, top, width, height)));
            felt.append(sf::Vertex(sf::Vector2f(x0, y1), feltColorAt(x0, y1, left, top, width, height)));
        }
    }
    window.draw(felt);

    // 6. Bantalan (cushion) di keempat sisi meja, menempel di antara bingkai kayu dan kain hijau.
    // Digambar sebelum lubang, sehingga ujung bantalan yang dekat lubang tertutup bibir lubang.
    float g = CUSHION_GAP;
    drawCushion(window, sf::Vector2f(left + g, top),    sf::Vector2f(midX - g, top),    sf::Vector2f(0.f, -1.f)); // Atas kiri
    drawCushion(window, sf::Vector2f(midX + g, top),    sf::Vector2f(right - g, top),   sf::Vector2f(0.f, -1.f)); // Atas kanan
    drawCushion(window, sf::Vector2f(left + g, bottom), sf::Vector2f(midX - g, bottom), sf::Vector2f(0.f, 1.f));  // Bawah kiri
    drawCushion(window, sf::Vector2f(midX + g, bottom), sf::Vector2f(right - g, bottom), sf::Vector2f(0.f, 1.f)); // Bawah kanan
    drawCushion(window, sf::Vector2f(left, top + g),    sf::Vector2f(left, bottom - g), sf::Vector2f(-1.f, 0.f)); // Kiri
    drawCushion(window, sf::Vector2f(right, top + g),   sf::Vector2f(right, bottom - g), sf::Vector2f(1.f, 0.f)); // Kanan

    // 7. Enam lubang: bibir merah gelap, lubang hitam, dan bayangan dalam
    for (int i = 0; i < POCKET_COUNT; i++) {
        float r = pockets[i].radius; // Mengambil ukuran lubang
        sf::Vector2f c = pockets[i].center;

        dotAt(window, c, r + POCKET_RIM, sf::Color(66, 16, 22));        // Bibir lubang merah gelap
        dotAt(window, c, r, sf::Color(8, 6, 8));                        // Lubang hitam
        dotAt(window, sf::Vector2f(c.x, c.y + 2.f), r - 4.f, sf::Color(0, 0, 0)); // Bagian paling dalam
    }
}

const Pocket* PoolTable::getPockets() const { return pockets; }

bool PoolTable::checkPocket(Ball& ball) {
    if (ball.getIsPocketed()) return false; // Abaikan bola yang sudah masuk lubang

    sf::Vector2f pos = ball.getPosition(); // Mengambil posisi bola
    int count = sizeof(pockets) / sizeof(pockets[0]); // Menghitung jumlah lubang

    for (int i = 0; i < count; i++) {
        float dx = pos.x - pockets[i].center.x; // Selisih posisi horizontal bola ke lubang
        float dy = pos.y - pockets[i].center.y; // Selisih posisi vertikal bola ke lubang
        float r = pockets[i].radius;            // Mengambil ukuran lubang

        if (dx * dx + dy * dy < r * r) { // Pusat bola berada di dalam lubang
            ball.pocket();               // Menandai bola masuk lubang dan menghentikannya
            return true;                 // Bola berhasil masuk lubang
        }
    }
    return false; // Bola tidak masuk lubang mana pun
}

int PoolTable::getPocketCount() const { return POCKET_COUNT; }

sf::FloatRect PoolTable::getPlayArea() const {
    return sf::FloatRect(position.x, position.y, width, height);
}

sf::Vector2f PoolTable::getPosition() const { return position; }
float PoolTable::getWidth() const { return width; }
float PoolTable::getHeight() const { return height; }

bool PoolTable::checkBoundary(Ball& ball) {
    if (ball.getIsPocketed()) return false; // Abaikan bola yang sudah masuk lubang

    sf::Vector2f pos = ball.getPosition(); // Mengambil posisi bola
    sf::Vector2f vel = ball.getVelocity(); // Mengambil kecepatan bola
    float r = ball.getRadius(); // Mengambil jari-jari bola

    // Menentukan batas gerak bola agar tidak melewati dinding
    float leftLimit   = position.x + r; // Batas kiri meja
    float rightLimit  = position.x + width - r; // Batas kanan meja
    float topLimit    = position.y + r; // Batas atas meja
    float bottomLimit = position.y + height - r; // Batas bawah meja

    bool bounced = false; // Menandai apakah bola memantul

    if (pos.x < leftLimit) {
        pos.x = leftLimit; // Mengembalikan bola ke batas kiri
        vel.x = std::fabs(vel.x) * WALL_BOUNCE; // Memantulkan bola ke kanan
        bounced = true;
    } else if (pos.x > rightLimit) {
        pos.x = rightLimit; // Mengembalikan bola ke batas kanan
        vel.x = -std::fabs(vel.x) * WALL_BOUNCE; // Memantulkan bola ke kiri
        bounced = true;
    }

    if (pos.y < topLimit) {
        pos.y = topLimit; // Mengembalikan bola ke batas atas
        vel.y = std::fabs(vel.y) * WALL_BOUNCE; // Memantulkan bola ke bawah
        bounced = true;
    } else if (pos.y > bottomLimit) {
        pos.y = bottomLimit; // Mengembalikan bola ke batas bawah
        vel.y = -std::fabs(vel.y) * WALL_BOUNCE; // Memantulkan bola ke atas
        bounced = true;
    }

    if (bounced) {
        ball.setPosition(pos); // Memperbarui posisi bola setelah memantul
        ball.setVelocity(vel); // Memperbarui kecepatan bola
    }
    return bounced; // Mengembalikan status pantulan bola
}
