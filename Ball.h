#ifndef BALL_H
#define BALL_H

#include "Types.h"

class Ball {
private:
    sf::Vector2f position;       // Menyimpan posisi bola saat ini
    sf::Vector2f startPosition;  // Menyimpan posisi awal bola untuk reset
    sf::Vector2f velocity;       // Menyimpan kecepatan bola
    float radius;                // Menyimpan ukuran jari-jari bola
    BallType ballType;           // Menentukan jenis bola
    bool isPocketed;             // Mengecek apakah bola masuk lubang
    sf::CircleShape shape;       // Bentuk lingkaran bola
    sf::Vector3f spots[6];       // Menyimpan posisi enam bintik pada bola
    sf::Color spotColor;         // Menentukan warna bintik bola

    void roll(sf::Vector2f delta);                    // Mengatur efek bola saat menggelinding
    void rotateSpots(sf::Vector3f axis, float angle); // Memutar posisi bintik pada bola

public:
    // Membuat objek bola dengan posisi, ukuran, jenis, dan warna
    Ball(float x, float y, float r, BallType type, sf::Color color);

    void move(float dt);                    // Menggerakkan bola berdasarkan waktu
    void applyForce(sf::Vector2f force);    // Memberikan gaya pada bola
    void stop();                            // Menghentikan pergerakan bola
    bool checkCollision(Ball& other);       // Mengecek tabrakan dengan bola lain
    void resetPosition();                   // Mengembalikan bola ke posisi awal
    bool isMoving() const;                  // Mengecek apakah bola sedang bergerak
    void pocket();                           // Mengatur status bola saat masuk lubang

    void draw(sf::RenderWindow& window);     // Menampilkan bola ke layar

    sf::Vector2f getPosition() const;       // Mengambil posisi bola
    void setPosition(sf::Vector2f newPosition); // Mengubah posisi bola
    sf::Vector2f getVelocity() const;       // Mengambil kecepatan bola
    void setVelocity(sf::Vector2f newVelocity); // Mengubah kecepatan bola
    float getRadius() const;                // Mengambil ukuran jari-jari bola
    BallType getType() const;               // Mengambil jenis bola
    sf::Color getColor() const;             // Mengambil warna bola
    bool getIsPocketed() const;             // Mengambil status bola masuk lubang
};

#endif

