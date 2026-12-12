#include "Cue.h"
#include <cmath>

static const float PI = 3.14159265f;
static const float STICK_LENGTH = 260.f;
static const float STICK_THICKNESS = 6.f;
static const float TIP_LENGTH = 10.f;
static const float GAP = 8.f;
static const float GUIDE_LENGTH = 800.f;

static const float MAX_POWER = 1800.f;      // baru: batas kekuatan (piksel/detik)
static const float CHARGE_SPEED = 1200.f;   // baru: kekuatan bertambah per detik saat klik ditahan
static const float MAX_PULL_BACK = 60.f;    // baru: jarak stik ditarik ke belakang saat kekuatan penuh

// warna indikator: hijau -> kuning -> merah
static sf::Color powerColor(float t) {
    sf::Color a, b;
    float u;
    if (t < 0.5f) { a = sf::Color(60, 200, 90);  b = sf::Color(240, 210, 60); u = t / 0.5f; }
    else          { a = sf::Color(240, 210, 60); b = sf::Color(220, 60, 50);  u = (t - 0.5f) / 0.5f; }
    return sf::Color((sf::Uint8)(a.r + (b.r - a.r) * u),
                     (sf::Uint8)(a.g + (b.g - a.g) * u),
                     (sf::Uint8)(a.b + (b.b - a.b) * u));
}

// Menggambar garis tebal dari a ke b
static void drawLine(sf::RenderWindow& w, sf::Vector2f a, sf::Vector2f b,
                     float thickness, sf::Color c) {
    sf::Vector2f d = b - a;
    float len = std::sqrt(d.x * d.x + d.y * d.y);
    if (len < 0.5f) return;
    sf::RectangleShape r(sf::Vector2f(len, thickness));
    r.setOrigin(0.f, thickness / 2.f);
    r.setPosition(a);
    r.setRotation(std::atan2(d.y, d.x) * 180.f / PI);
    r.setFillColor(c);
    w.draw(r);
}

Cue::Cue() : angle(0.f), power(0.f), isAiming(true) {}

void Cue::aim(sf::Vector2f mousePosition, sf::Vector2f cueBallPosition) {
    sf::Vector2f diff = mousePosition - cueBallPosition; // Menghitung arah dari bola ke posisi mouse
    if (diff.x == 0.f && diff.y == 0.f) return; // Abaikan jika mouse tepat di posisi bola
    angle = std::atan2(diff.y, diff.x); // Menghitung sudut arah bidikan
}

void Cue::chargePower(float dt) {
    power += CHARGE_SPEED * dt; // Menambah kekuatan berdasarkan waktu
    if (power > MAX_POWER) power = MAX_POWER; // Membatasi kekuatan agar tidak melebihi maksimum
}

void Cue::releaseShot(Ball& cueBall) {
    if (power <= 0.f) return; // Tidak melakukan pukulan jika belum ada kekuatan

    sf::Vector2f dir(std::cos(angle), std::sin(angle)); // Menentukan arah gerakan bola
    cueBall.applyForce(dir * power); // Memberikan gaya pada bola sesuai kekuatan pukulan
    isAiming = false; // Menyembunyikan stik setelah pukulan dilakukan
}
void Cue::resetPower() {
    power = 0.f;
}

void Cue::setPowerRatio(float ratio) {
    if (ratio < 0.f) ratio = 0.f;
    if (ratio > 1.f) ratio = 1.f;
    power = ratio * MAX_POWER;
}

void Cue::draw(sf::RenderWindow& window, const std::vector<Ball>& balls) {
    const Ball& cueBall = balls[0];
    if (!isAiming || cueBall.getIsPocketed()) return;

    sf::Vector2f dir(std::cos(angle), std::sin(angle));
    sf::Vector2f ballPos = cueBall.getPosition();
    float degrees = angle * 180.f / PI + 180.f;

    // ===== GARIS PENUNJUK ARAH =====
    // Cari bola target pertama yang terkena sinar dari bola putih
    int hitIndex = -1;
    float hitT = GUIDE_LENGTH;
    for (size_t i = 1; i < balls.size(); i++) {
        if (balls[i].getIsPocketed()) continue;
        sf::Vector2f f = balls[i].getPosition() - ballPos;
        float proj = f.x * dir.x + f.y * dir.y;           // jarak searah bidikan
        if (proj <= 0.f) continue;                         // bola ada di belakang
        float sumR = cueBall.getRadius() + balls[i].getRadius();
        float d2 = f.x * f.x + f.y * f.y - proj * proj;    // jarak tegak lurus ke sinar (kuadrat)
        if (d2 > sumR * sumR) continue;                    // sinar tidak mengenai bola
        float t = proj - std::sqrt(sumR * sumR - d2);      // jarak sampai bola putih menyentuh
        if (t < hitT) { hitT = t; hitIndex = (int)i; }
    }

    sf::Color lineColor(255, 255, 255, 230);
    sf::Vector2f ghost = ballPos + dir * hitT;             // posisi bola putih saat tabrakan
    drawLine(window, ballPos + dir * (cueBall.getRadius() + 2.f), ghost, 2.f, lineColor);

    if (hitIndex != -1) {
        sf::Vector2f objPos = balls[hitIndex].getPosition();
        sf::Vector2f n = objPos - ghost;                   // arah bola target setelah tabrakan
        float nl = std::sqrt(n.x * n.x + n.y * n.y);
        n /= nl;

        // Lingkaran di titik tabrakan
        sf::CircleShape ring(cueBall.getRadius());
        ring.setOrigin(cueBall.getRadius(), cueBall.getRadius());
        ring.setPosition(ghost);
        ring.setFillColor(sf::Color(255, 255, 255, 40));
        ring.setOutlineThickness(2.f);
        ring.setOutlineColor(lineColor);
        window.draw(ring);

        // Arah bola target
        drawLine(window, objPos, objPos + n * 70.f, 2.f, lineColor);

        // Arah bola putih setelah tabrakan (tegak lurus arah bola target)
        float dn = dir.x * n.x + dir.y * n.y;
        sf::Vector2f tang = dir - n * dn;
        float tl = std::sqrt(tang.x * tang.x + tang.y * tang.y);
        if (tl > 0.05f) {                                  // pukulan lurus: bola putih berhenti, tak ada garis
            tang /= tl;
            drawLine(window, ghost, ghost + tang * 40.f, 2.f, lineColor);
        }
    }

    // ===== STIK (tidak berubah) =====
    float pull = getPowerRatio() * MAX_PULL_BACK;
    sf::Vector2f tipPos = ballPos - dir * (cueBall.getRadius() + GAP + pull);

    sf::RectangleShape shaft(sf::Vector2f(STICK_LENGTH - TIP_LENGTH, STICK_THICKNESS));
    shaft.setOrigin(0.f, STICK_THICKNESS / 2.f);
    shaft.setPosition(tipPos - dir * TIP_LENGTH);
    shaft.setRotation(degrees);
    shaft.setFillColor(sf::Color(166, 112, 56));

    sf::RectangleShape tip(sf::Vector2f(TIP_LENGTH, STICK_THICKNESS));
    tip.setOrigin(0.f, STICK_THICKNESS / 2.f);
    tip.setPosition(tipPos);
    tip.setRotation(degrees);
    tip.setFillColor(sf::Color(235, 225, 205));

    window.draw(shaft);
    window.draw(tip);
}

void Cue::drawPowerBar(sf::RenderWindow& window, sf::Vector2f position) {
    if (!isAiming) return; // Tidak menampilkan indikator jika pemain tidak membidik

    const float W = 300.f; // Menentukan lebar indikator
    const float H = 18.f; // Menentukan tinggi indikator
    float ratio = getPowerRatio(); // Mengambil persentase kekuatan pukulan

    sf::RectangleShape back(sf::Vector2f(W, H)); // Membuat latar indikator
    back.setPosition(position); // Mengatur posisi indikator
    back.setFillColor(sf::Color(50, 50, 50)); // Memberi warna gelap pada latar
    back.setOutlineThickness(2.f); // Mengatur ketebalan garis tepi
    back.setOutlineColor(sf::Color(200, 200, 200)); // Memberi warna garis tepi
    window.draw(back); // Menampilkan latar indikator

    sf::RectangleShape fill(sf::Vector2f(W * ratio, H)); // Membuat bagian pengisi sesuai kekuatan
    fill.setPosition(position); // Mengatur posisi pengisi
    fill.setFillColor(powerColor(ratio)); // Mengatur warna berdasarkan tingkat kekuatan
    window.draw(fill); // Menampilkan pengisi indikator
}

void Cue::setAngle(float newAngle) { angle = newAngle; }
void Cue::setAiming(bool aiming) { isAiming = aiming; }
float Cue::getAngle() const { return angle; }
float Cue::getPower() const { return power; }
float Cue::getPowerRatio() const { return power / MAX_POWER; }
bool Cue::getIsAiming() const { return isAiming; }
