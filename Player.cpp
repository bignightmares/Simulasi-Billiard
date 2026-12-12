#include "Player.h"

Player::Player()
    : name(""), score(0), shotCount(0) {} // Pemain baru: tanpa nama, skor dan pukulan 0

Player::Player(const std::string& playerName)
    : name(playerName), score(0), shotCount(0) {} // Pemain baru dengan nama yang diberikan

void Player::setName(const std::string& newName) {
    name = newName; // Mengubah nama pemain
}

std::string Player::getName() const {
    return name; // Mengembalikan nama pemain
}

void Player::addScore(int points) {
    score += points; // Menambah skor sebanyak poin yang diberikan
}

int Player::getScore() const {
    return score; // Mengembalikan skor pemain
}

void Player::addShot() {
    shotCount++; // Menambah jumlah pukulan satu kali
}

int Player::getShotCount() const {
    return shotCount; // Mengembalikan jumlah pukulan
}

void Player::reset() {
    score = 0;     // Mengatur ulang skor
    shotCount = 0; // Mengatur ulang jumlah pukulan
}
