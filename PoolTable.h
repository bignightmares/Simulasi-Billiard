#ifndef POOLTABLE_H
#define POOLTABLE_H

#include "Types.h"
#include "Ball.h"

class PoolTable {
private:
    sf::Vector2f position;
    float width;
    float height;

    static const int POCKET_COUNT = 6;   // jumlah lubang pada meja
    Pocket pockets[POCKET_COUNT];        // Menyimpan enam posisi lubang meja

public:
    // Membuat meja berdasarkan posisi, lebar, dan tinggi
    PoolTable(float x, float y, float w, float h);

    void draw(sf::RenderWindow& window); // Menampilkan meja ke layar
    bool checkBoundary(Ball& ball);      // Mengecek tabrakan bola dengan batas meja
    bool checkPocket(Ball& ball);        // Mengecek apakah bola masuk ke lubang

    const Pocket* getPockets() const;    // Mengambil data enam lubang meja
    int getPocketCount() const;          // Mengambil jumlah lubang meja
    sf::FloatRect getPlayArea() const;   // Mengambil batas area permainan
    sf::Vector2f getPosition() const;    // Mengambil posisi meja
    float getWidth() const;              // Mengambil lebar meja
    float getHeight() const;             // Mengambil tinggi meja
};

#endif

