#ifndef PLAYER_H
#define PLAYER_H

#include <string>

class Player {
private:
    std::string name;   // Menyimpan nama pemain
    int score;          // Menyimpan skor pemain
    int shotCount;      // Menyimpan jumlah pukulan yang sudah dilakukan

public:
    Player();                                // Membuat pemain tanpa nama dengan skor 0
    Player(const std::string& playerName);   // Membuat pemain dengan nama tertentu

    void setName(const std::string& newName); // Mengubah nama pemain
    std::string getName() const;              // Mengambil nama pemain

    void addScore(int points);   // Menambah skor pemain
    int getScore() const;        // Mengambil skor pemain

    void addShot();              // Mencatat satu pukulan
    int getShotCount() const;    // Mengambil jumlah pukulan

    void reset();                // Mengatur ulang skor dan pukulan (nama tetap)
};

#endif
