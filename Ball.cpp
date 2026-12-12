#include "Ball.h"
#include <cmath>

static const float FRICTION_PER_FRAME = 0.985f;  // makin kecil, bola makin cepat melambat
static const float STOP_SPEED = 8.f;             // di bawah ini (piksel/detik) bola dianggap berhenti
static const float BALL_RESTITUTION = 0.98f;   // sebelumnya 0.95f
static const float MAX_ROLL_PER_STEP = 0.12f;
 
Ball::Ball(float x, float y, float r, BallType type, sf::Color color)
    : position(x, y), startPosition(x, y), velocity(0.f, 0.f), // Atur posisi awal dan kecepatan bola
      radius(r), ballType(type), isPocketed(false) // Simpan ukuran, jenis, dan status bola
{
    shape.setRadius(radius); // Atur jari-jari bola
    shape.setOrigin(radius, radius); // Posisikan titik acuan di tengah bola
    shape.setFillColor(color); // Atur warna bola
    shape.setOutlineThickness(1.5f); // Atur ketebalan garis tepi
    shape.setOutlineColor(sf::Color(0, 0, 0, 120)); // Beri garis tepi hitam transparan
    
    // enam bintik: depan-belakang, kiri-kanan, atas-bawah
    spots[0] = sf::Vector3f( 1.f,  0.f,  0.f);
    spots[1] = sf::Vector3f(-1.f,  0.f,  0.f);
    spots[2] = sf::Vector3f( 0.f,  1.f,  0.f);
    spots[3] = sf::Vector3f( 0.f, -1.f,  0.f);
    spots[4] = sf::Vector3f( 0.f,  0.f,  1.f);
    spots[5] = sf::Vector3f( 0.f,  0.f, -1.f);

    spotColor = (type == CUE_BALL) ? sf::Color(190, 50, 50)
                                   : sf::Color(255, 255, 255, 230);

    // orientasi awal acak supaya tiap bola terlihat berbeda
    float a = (std::rand() % 628) / 100.f;
    float t = (std::rand() % 628) / 100.f;
    rotateSpots(sf::Vector3f(std::cos(a), std::sin(a), 0.f), t);
}

void Ball::move(float dt) {
    if (isPocketed) return; // Bola tidak bergerak jika sudah masuk lubang

    sf::Vector2f delta = velocity * dt; // Menghitung jarak perpindahan bola
    position += delta; // Memperbarui posisi bola
    roll(delta); // Memutar bola sesuai jarak tempuh

    float factor = std::pow(FRICTION_PER_FRAME, dt * 60.f); // Menghitung pengaruh gesekan
    velocity *= factor; // Mengurangi kecepatan bola akibat gesekan

    float speed = std::sqrt(velocity.x * velocity.x + velocity.y * velocity.y); // Menghitung kecepatan total bola
    if (speed < STOP_SPEED)
        stop(); // Menghentikan bola jika kecepatannya terlalu kecil
}
void Ball::applyForce(sf::Vector2f force) {
    velocity += force;                   // dorongan menambah kecepatan
}

void Ball::stop() {
    velocity = sf::Vector2f(0.f, 0.f);
}

void Ball::resetPosition() {
    position = startPosition;
    velocity = sf::Vector2f(0.f, 0.f);
    isPocketed = false;
}

bool Ball::isMoving() const {
    return velocity.x != 0.f || velocity.y != 0.f;
}

void Ball::pocket() {
    isPocketed = true;
    stop();
}

void Ball::draw(sf::RenderWindow& window) {
    if (isPocketed) return;
    shape.setPosition(position);
    window.draw(shape);

    // bintik di permukaan: hanya yang menghadap layar (z positif)
    for (int i = 0; i < 6; i++) {
        if (spots[i].z < 0.05f) continue;
        float dotR = radius * 0.28f * spots[i].z;   // makin ke tepi, makin kecil
        sf::CircleShape dot(dotR);
        dot.setOrigin(dotR, dotR);
        dot.setPosition(position.x + spots[i].x * radius,
                        position.y + spots[i].y * radius);
        dot.setFillColor(spotColor);
        window.draw(dot);
    }

    // kilau cahaya tetap di kiri atas, supaya bola terlihat bulat
    float hr = radius * 0.25f;
    sf::CircleShape highlight(hr);
    highlight.setOrigin(hr, hr);
    highlight.setPosition(position.x - radius * 0.35f, position.y - radius * 0.35f);
    highlight.setFillColor(sf::Color(255, 255, 255, 90));
    window.draw(highlight);
}
sf::Vector2f Ball::getPosition() const { return position; }
void Ball::setPosition(sf::Vector2f newPosition) { position = newPosition; }
sf::Vector2f Ball::getVelocity() const { return velocity; }
void Ball::setVelocity(sf::Vector2f newVelocity) { velocity = newVelocity; }
float Ball::getRadius() const { return radius; }
BallType Ball::getType() const { return ballType; }
sf::Color Ball::getColor() const { return shape.getFillColor(); }

bool Ball::getIsPocketed() const { return isPocketed; }
bool Ball::checkCollision(Ball& other) {
    if (isPocketed || other.isPocketed) return false; // Abaikan bola yang sudah masuk lubang

    sf::Vector2f diff = other.position - position; // Menghitung jarak posisi kedua bola
    float dist2 = diff.x * diff.x + diff.y * diff.y; // Menghitung kuadrat jarak kedua bola
    float minDist = radius + other.radius; // Menentukan jarak minimum agar kedua bola tidak bertumpuk

    if (dist2 >= minDist * minDist || dist2 == 0.f)
        return false; // Tidak ada tabrakan jika bola belum bersentuhan

    float dist = std::sqrt(dist2); // Menghitung jarak sebenarnya
    sf::Vector2f n = diff / dist; // Menentukan arah tabrakan

    // Memisahkan bola yang saling bertumpuk
    float overlap = minDist - dist; // Menghitung seberapa besar kedua bola bertumpuk
    position -= n * (overlap / 2.f); // Menggeser bola pertama
    other.position += n * (overlap / 2.f); // Menggeser bola kedua

    // Menghitung kecepatan kedua bola saat saling mendekat
    sf::Vector2f rel = velocity - other.velocity; // Menghitung kecepatan relatif
    float approach = rel.x * n.x + rel.y * n.y; // Menghitung kecepatan pada arah tabrakan
    if (approach <= 0.f) return true; // Tidak mengubah kecepatan jika bola saling menjauh

    // Menghitung perubahan kecepatan akibat tabrakan
    float impulse = (1.f + BALL_RESTITUTION) / 2.f * approach; // Menghitung besar dorongan saat tabrakan
    velocity -= n * impulse; // Memperbarui kecepatan bola pertama
    other.velocity += n * impulse; // Memperbarui kecepatan bola kedua

    return true; // Menandakan bahwa tabrakan berhasil terdeteksi
}
// memutar semua bintik mengelilingi sumbu (panjang 1) sebesar angle radian
void Ball::rotateSpots(sf::Vector3f axis, float angle) {
    float c = std::cos(angle), s = std::sin(angle);
    for (int i = 0; i < 6; i++) {
        sf::Vector3f p = spots[i];
        float dot = axis.x * p.x + axis.y * p.y + axis.z * p.z;
        sf::Vector3f cross(axis.y * p.z - axis.z * p.y,
                           axis.z * p.x - axis.x * p.z,
                           axis.x * p.y - axis.y * p.x);
        spots[i] = sf::Vector3f(p.x * c + cross.x * s + axis.x * dot * (1.f - c),
                                p.y * c + cross.y * s + axis.y * dot * (1.f - c),
                                p.z * c + cross.z * s + axis.z * dot * (1.f - c));
    }
}

// bola berputar sesuai jarak yang ditempuh
void Ball::roll(sf::Vector2f delta) {
    float dist = std::sqrt(delta.x * delta.x + delta.y * delta.y);
    if (dist == 0.f) return;

    float angle = dist / radius;                    // jarak tempuh / jari-jari = sudut putar
    if (angle > MAX_ROLL_PER_STEP) angle = MAX_ROLL_PER_STEP;

    // sumbu putar tegak lurus arah gerak
    sf::Vector3f axis(-delta.y / dist, delta.x / dist, 0.f);
    rotateSpots(axis, angle);
}
