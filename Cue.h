#ifndef CUE_H
#define CUE_H

#include "Types.h"
#include "Ball.h"
#include <vector>

class Cue {
private:
    float angle;      // Menyimpan arah pukulan dalam radian
    float power;      // Menyimpan kekuatan pukulan
    bool isAiming;    // Menandakan apakah pemain sedang membidik

public:
    Cue(); // Membuat objek stik biliar

    void aim(sf::Vector2f mousePosition, sf::Vector2f cueBallPosition); // Mengatur arah bidikan
    void chargePower(float dt); // Menambah kekuatan pukulan berdasarkan waktu
    void releaseShot(Ball& cueBall); // Melakukan pukulan pada bola putih
    void resetPower(); // Mengatur ulang kekuatan pukulan

    void draw(sf::RenderWindow& window, const std::vector<Ball>& balls); // sebelumnya (window, const Ball& cueBall)
    void drawPowerBar(sf::RenderWindow& window, sf::Vector2f position); // Menampilkan indikator kekuatan
    void setPowerRatio(float ratio); // Mengatur kekuatan langsung (0 sampai 1)

    void setAngle(float newAngle); // Mengubah arah pukulan
    void setAiming(bool aiming); // Mengatur status membidik
    float getAngle() const; // Mengambil sudut pukulan
    float getPower() const; // Mengambil kekuatan pukulan
    float getPowerRatio() const; // Mengambil perbandingan kekuatan pukulan (0 sampai 1)
    bool getIsAiming() const; // Mengambil status membidik
};

#endif

