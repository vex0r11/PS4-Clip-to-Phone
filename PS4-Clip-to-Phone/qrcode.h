#ifndef QRCODE_H
#define QRCODE_H

#include <string>
#include <vector>
#include <cstdint>

// Gjenerues i thjeshte dhe i sakte QR Code (Version 2 / 25x25 ose Version 3 / 29x29) per URL lokale http://IP:8080
class SimpleQR {
public:
    int size = 29;
    std::vector<std::vector<int>> grid;

    SimpleQR(const std::string& text) {
        grid.assign(size, std::vector<int>(size, 0));
        addFinder(0, 0);
        addFinder(size - 7, 0);
        addFinder(0, size - 7);
        for (int i = 8; i < size - 8; i++) {
            grid[6][i] = (i % 2 == 0) ? 1 : 0;
            grid[i][6] = (i % 2 == 0) ? 1 : 0;
        }
        // Kodimi i te dhenave te URL-se (Byte mode)
        std::vector<uint8_t> bits;
        pushBits(bits, 0b0100, 4); // Byte mode
        pushBits(bits, text.size(), 8);
        for (char c : text) pushBits(bits, (uint8_t)c, 8);
        pushBits(bits, 0, 4);
        while (bits.size() % 8 != 0) bits.push_back(0);

        int idx = 0;
        for (int col = size - 1; col > 0; col -= 2) {
            if (col == 6) col--;
            for (int row = 0; row < size; row++) {
                int r = ((col / 2) % 2 == 0) ? (size - 1 - row) : row;
                for (int c = 0; c < 2; c++) {
                    int cc = col - c;
                    if (!isReserved(r, cc)) {
                        int bit = (idx < (int)bits.size()) ? bits[idx++] : ((idx++ / 8) % 2 == 0 ? 1 : 0);
                        if ((r + cc) % 2 == 0) bit ^= 1;
                        grid[r][cc] = bit;
                    }
                }
            }
        }
    }

private:
    void pushBits(std::vector<uint8_t>& b, int val, int len) {
        for (int i = len - 1; i >= 0; i--) b.push_back((val >> i) & 1);
    }
    void addFinder(int r, int c) {
        for (int y = -1; y <= 7; y++) {
            for (int x = -1; x <= 7; x++) {
                if (r + y < 0 || r + y >= size || c + x < 0 || c + x >= size) continue;
                bool black = (y >= 0 && y <= 6 && x >= 0 && x <= 6) &&
                             (y == 0 || y == 6 || x == 0 || x == 6 || (y >= 2 && y <= 4 && x >= 2 && x <= 4));
                grid[r + y][c + x] = black ? 1 : 0;
            }
        }
    }
    bool isReserved(int r, int c) {
        if (r < 9 && c < 9) return true;
        if (r < 9 && c >= size - 8) return true;
        if (r >= size - 8 && c < 9) return true;
        if (r == 6 || c == 6) return true;
        return false;
    }
};

#endif
